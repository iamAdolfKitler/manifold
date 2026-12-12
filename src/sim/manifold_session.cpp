#include "sim/manifold_session.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace mf {

namespace {

constexpr double kTwoPi = 6.283185307179586;

} // namespace

ManifoldSession::ManifoldSession() {
    exh_hist_.assign(240, 0.0f);
    int_hist_.assign(240, 0.0f);
    cyl0_p_720_.assign(180, 1.0f);
    cyl0_t_720_.assign(180, 320.0f);
    select_preset(0, true);
}

void ManifoldSession::select_preset(int idx, bool auto_start) {
    const auto& all = get_engine_presets();
    preset_idx_ = std::clamp(idx, 0, static_cast<int>(all.size()) - 1);
    const EnginePreset& pr = all[static_cast<std::size_t>(preset_idx_)];
    engine_ = std::make_unique<nogravity::EngineSimulator>(pr.spec);
    spark_advance_deg = pr.default_spark_deg;
    dyno_target_rpm = std::min(4000.0, pr.spec.redline_rpm * 0.55);
    throttle = 0.0;
    gear = 0;
    clutch = 1.0;
    reset(auto_start);
}

void ManifoldSession::reset(bool running) {
    const EnginePreset& pr = preset();
    engine_->reset(running ? pr.idle_rpm : 0.0);
    std::fill(exh_hist_.begin(), exh_hist_.end(), 0.0f);
    std::fill(int_hist_.begin(), int_hist_.end(), 0.0f);
    std::fill(cyl0_p_720_.begin(), cyl0_p_720_.end(), 1.0f);
    std::fill(cyl0_t_720_.begin(), cyl0_t_720_.end(), 320.0f);
    fire_glow_.fill(0.0f);
    pv_building_.clear();
    pv_display_.clear();
    last_cyl0_deg_ = 0.0;
    vehicle_speed_ms = 0.0;
    fuel_consumed_l = 0.0;
    dyno_sweeping = false;

    int num_bins = static_cast<int>(std::ceil((pr.spec.redline_rpm + 500.0) / 250.0)) + 1;
    dyno_bins_.resize(static_cast<std::size_t>(num_bins));
    for (int b = 0; b < num_bins; ++b) {
        dyno_bins_[static_cast<std::size_t>(b)] = {b * 250.0f, 0.0f, 0.0f, false};
    }

    // Warm up engine thermodynamically for smooth frame-1 idle
    if (running) {
        nogravity::EngineControls warm;
        warm.throttle = pr.idle_throttle;
        warm.spark_advance_deg = spark_advance_deg;
        for (int s = 0; s < 45; ++s) {
            engine_->step(0.004, warm);
        }
    }
}

void ManifoldSession::start_dyno_sweep() {
    const EnginePreset& pr = preset();
    ignition_on = true;
    dyno_on = true;
    dyno_hold = false;
    dyno_sweeping = true;
    dyno_target_rpm = pr.dyno_min_rpm;
    throttle = 1.0;
    for (auto& b : dyno_bins_) b.recorded = false;
}

void ManifoldSession::update(float frame_dt) {
    auto t0 = std::chrono::steady_clock::now();
    const EnginePreset& pr = preset();

    double clamped_dt = std::clamp(static_cast<double>(frame_dt), 0.001, 0.035);
    double sim_dt = clamped_dt * std::clamp(sim_speed_mult, 0.05, 1.5);

    if (dyno_sweeping) {
        dyno_target_rpm += (pr.spec.redline_rpm * 0.26) * clamped_dt;
        throttle = 1.0;
        if (dyno_target_rpm >= pr.spec.redline_rpm) {
            dyno_target_rpm = pr.spec.redline_rpm;
            dyno_sweeping = false;
        }
    }

    constexpr int kSubSlices = 64;
    double slice_dt = sim_dt / static_cast<double>(kSubSlices);

    for (int sl = 0; sl < kSubSlices; ++sl) {
        auto tel_now = engine_->telemetry();
        double rpm = tel_now.rpm;

        // 1. Throttle + Smart Idle Air Control (IAC) + Overrun Fuel Cut (DFCO)
        double eff_thr = throttle;
        dfco_active = false;

        if (starter_on && rpm < 480.0) {
            // Cranking air bypass lets cylinders inhale & fire reliably from 0 RPM
            eff_thr = std::max(eff_thr, pr.idle_throttle * 1.45);
        } else if (ignition_on && !dyno_on && rpm > 120.0) {
            if (throttle < 0.025 && rpm > pr.idle_rpm * 1.30) {
                // Coastdown overrun fuel cut + sealed butterfly for brisk neutral deceleration!
                eff_thr = 0.0;
                dfco_active = true;
            } else if (rpm < pr.idle_rpm + 180.0 && eff_thr < pr.idle_throttle * 1.25) {
                // Smooth proportional IAC bypass around idle speed
                double err = std::max(0.0, (pr.idle_rpm + 40.0) - rpm);
                double iac = pr.idle_throttle * std::clamp(err / 240.0 + 0.65, 0.0, 1.6);
                eff_thr = std::max(eff_thr, iac);
            }
        }

        // 2. Dyno load brake (PD governor) + vehicle driveline load
        gear = std::clamp(gear, 0, pr.num_gears);
        double load_nm = 0.0;
        double drive_load_nm = 0.0;
        if (dyno_on) {
            double hold_rpm = dyno_hold ? std::max(1000.0, dyno_target_rpm) : dyno_target_rpm;
            double err = rpm - hold_rpm;
            if (err > -120.0) {
                load_nm = std::max(0.0, tel_now.indicated_torque_nm + 1.15 * err);
            }
        } else if (gear > 0 && gear <= pr.num_gears && clutch > 0.05) {
            double total_ratio = pr.gear_ratios[static_cast<std::size_t>(gear)] * pr.final_drive;
            double eng_omega = rpm * (kTwoPi / 60.0);
            double wheel_omega = vehicle_speed_ms / pr.wheel_radius_m;
            double target_omega = wheel_omega * total_ratio;
            double d_omega = eng_omega - target_omega;

            // Analytical reflected-inertia driveline clutch solver (snaps shifts cleanly in ~0.12s, zero rubberband!)
            double i_eng = pr.spec.flywheel_inertia_kgm2 + 0.03;
            double i_wheel = pr.vehicle_mass_kg * pr.wheel_radius_m * pr.wheel_radius_m;
            double i_inv = (1.0 / i_eng) + (total_ratio * total_ratio) / std::max(1.0, i_wheel);

            // Prevent instant standstill stall when slipping into 1st at 0 MPH & 0% throttle
            bool creep_launch = (vehicle_speed_ms < 2.2 && throttle < 0.06 && rpm < pr.idle_rpm * 1.15);
            double tau_clutch = creep_launch ? 0.55 : 0.0022;
            double raw_clutch_trq = (d_omega * clutch) / (std::max(slice_dt * 2.5, tau_clutch) * i_inv);
            double max_trq = pr.clutch_max_torque_nm * clutch;
            double clutch_torque = std::clamp(raw_clutch_trq, -max_trq, max_trq);
            load_nm = clutch_torque;
            drive_load_nm = clutch_torque;

            double wheel_torque = clutch_torque * total_ratio;
            bool high_df_car = (preset_idx_ == 4 || preset_idx_ == 9 || preset_idx_ == 11);
            double max_tire_n = pr.vehicle_mass_kg * 9.81 * (high_df_car ? 2.2 : 1.35);
            double traction_n = std::clamp(wheel_torque / pr.wheel_radius_m, -max_tire_n, max_tire_n);
            double aero_drag_n = 0.5 * 1.225 * pr.drag_area_cda * vehicle_speed_ms * vehicle_speed_ms;
            double roll_drag_n = (vehicle_speed_ms > 0.05) ? (0.014 * pr.vehicle_mass_kg * 9.81) : 0.0;
            double acc = (traction_n - aero_drag_n - roll_drag_n) / pr.vehicle_mass_kg;
            vehicle_speed_ms = std::max(0.0, vehicle_speed_ms + acc * slice_dt);
        } else {
            double aero_drag_n = 0.5 * 1.225 * pr.drag_area_cda * vehicle_speed_ms * vehicle_speed_ms;
            double roll_drag_n = (vehicle_speed_ms > 0.05) ? (0.014 * pr.vehicle_mass_kg * 9.81) : 0.0;
            vehicle_speed_ms = std::max(0.0, vehicle_speed_ms - ((aero_drag_n + roll_drag_n) / pr.vehicle_mass_kg) * slice_dt);
        }
        last_drive_load_nm_ = 0.85 * last_drive_load_nm_ + 0.15 * drive_load_nm;

        // High-torque geared starter motor curve (~280 RPM cranking speed, Bendix overrunning clutch above 450 RPM)
        double starter_trq = 0.0;
        if (starter_on && rpm < 460.0) {
            starter_trq = pr.starter_torque_nm * std::clamp(1.0 - rpm / 420.0, 0.0, 1.0);
        }

        nogravity::EngineControls ctrl;
        ctrl.throttle = eff_thr;
        ctrl.spark_advance_deg = spark_advance_deg;
        ctrl.load_torque_nm = load_nm;
        ctrl.starter_torque_nm = starter_trq;
        ctrl.fuel_cut = (!ignition_on) || dfco_active;

        engine_->step(slice_dt, ctrl);

        auto tel_after = engine_->telemetry();
        const auto& cyls = engine_->cylinders();
        fuel_consumed_l += (tel_after.fuel_flow_kg_s / 0.745) * slice_dt;

        double exh_kg_s = 0.0;
        double int_kg_s = 0.0;
        double disp_l = engine_->displacement_m3() * 1000.0;

        for (std::size_t ci = 0; ci < cyls.size(); ++ci) {
            const auto& c = cyls[ci];
            exh_kg_s += c.mdot_exh_kg_s;
            int_kg_s += std::max(0.0, c.mdot_in_kg_s);
            bool firing_now = (c.cycle_angle_deg >= (360.0 - spark_advance_deg) && c.cycle_angle_deg < 445.0 && c.temperature_k > 950.0);
            if (ci < fire_glow_.size()) {
                float target_glow = firing_now ? 1.0f : std::clamp(static_cast<float>((c.temperature_k - 450.0) / 2100.0) * 0.45f, 0.0f, 0.45f);
                fire_glow_[ci] = 0.78f * fire_glow_[ci] + 0.22f * target_glow;
            }
        }

        double norm_scale = 1.0 / std::max(0.035 * disp_l, 0.04);
        if ((sl & 1) == 0) {
            std::rotate(exh_hist_.begin(), exh_hist_.begin() + 1, exh_hist_.end());
            exh_hist_.back() = static_cast<float>(exh_kg_s * norm_scale);
            std::rotate(int_hist_.begin(), int_hist_.begin() + 1, int_hist_.end());
            int_hist_.back() = static_cast<float>(int_kg_s * norm_scale);
        }

        if (!cyls.empty()) {
            const auto& c0 = cyls[0];
            if (last_cyl0_deg_ > 540.0 && c0.cycle_angle_deg < 180.0 && pv_building_.size() >= 16) {
                pv_display_ = pv_building_;
                pv_building_.clear();
            }
            last_cyl0_deg_ = c0.cycle_angle_deg;
            pv_building_.push_back({
                static_cast<float>(c0.volume_m3 * 1e6),
                static_cast<float>(c0.pressure_pa * 1e-5)
            });
            if (pv_building_.size() > 480) pv_building_.erase(pv_building_.begin());

            int deg_bin = std::clamp(static_cast<int>(c0.cycle_angle_deg * 0.25), 0, static_cast<int>(cyl0_p_720_.size()) - 1);
            cyl0_p_720_[static_cast<std::size_t>(deg_bin)] = static_cast<float>(c0.pressure_pa * 1e-5);
            cyl0_t_720_[static_cast<std::size_t>(deg_bin)] = static_cast<float>(c0.temperature_k);
        }

        if (tel_after.rpm >= 750.0 && eff_thr > 0.35 && tel_after.brake_torque_nm > 0.0) {
            int bin = static_cast<int>(std::round(tel_after.rpm / 250.0));
            if (bin >= 0 && bin < static_cast<int>(dyno_bins_.size())) {
                auto& db = dyno_bins_[static_cast<std::size_t>(bin)];
                if (!db.recorded || eff_thr > 0.85) {
                    db.torque_nm = static_cast<float>(std::max<double>(db.torque_nm, tel_after.brake_torque_nm));
                    db.power_kw = static_cast<float>(std::max<double>(db.power_kw, tel_after.brake_power_kw));
                    db.recorded = true;
                }
            }
        }
    }

    auto tel_final = engine_->telemetry();
    air_scfm = tel_final.intake_air_flow_kg_s * 60.0 * 28.9;
    inst_afr = (ignition_on && !dfco_active) ? (pr.spec.stoich_afr / std::max(pr.spec.equivalence_ratio, 0.2)) : 99.9;
    ex_o2_norm = (ignition_on && !dfco_active) ? std::clamp(0.012 + (1.0 - throttle) * 0.035, 0.005, 0.21) : 0.209;

    // Fill AudioFrameTelemetry for phase-locked 44.1kHz waveguide + combustion synthesis
    const auto& final_cyls = engine_->cylinders();
    audio_tel_.num_cylinders = pr.spec.num_cylinders;
    audio_tel_.preset_index = preset_idx_;
    for (int i = 0; i < pr.spec.num_cylinders && i < 12; ++i) {
        const std::size_t ui = static_cast<std::size_t>(i);
        audio_tel_.crank_phase_deg[ui] = static_cast<float>(pr.spec.crank_phase_deg[ui]);
        audio_tel_.bank_angle_deg[ui] = static_cast<float>(pr.spec.bank_angle_deg[ui]);
        audio_tel_.cyl_blowdown_bar[ui] = static_cast<float>(final_cyls[ui].last_blowdown_pressure_pa * 1e-5);
        audio_tel_.cyl_peak_bar[ui] = static_cast<float>(final_cyls[ui].last_peak_pressure_pa * 1e-5);
    }
    audio_tel_.rpm = static_cast<float>(tel_final.rpm);
    audio_tel_.sim_speed_mult = static_cast<float>(sim_speed_mult);
    audio_tel_.throttle = static_cast<float>(throttle);
    audio_tel_.map_bar = static_cast<float>(tel_final.intake_manifold_pressure_pa * 1e-5);
    audio_tel_.exhaust_open_deg = static_cast<float>(pr.spec.exhaust_open_deg);
    audio_tel_.exhaust_close_deg = static_cast<float>(pr.spec.exhaust_close_deg);
    audio_tel_.intake_open_deg = static_cast<float>(pr.spec.intake_open_deg);
    audio_tel_.displacement_l = static_cast<float>(engine_->displacement_m3() * 1000.0);
    audio_tel_.redline_rpm = static_cast<float>(pr.spec.redline_rpm);
    audio_tel_.ignition_on = ignition_on;
    audio_tel_.fuel_cut = dfco_active;
    audio_tel_.starter_active = starter_on;
    audio_tel_.straight_cut_gears = pr.straight_cut_gears;
    audio_tel_.gear_whine_gain = static_cast<float>(pr.gear_whine_gain);
    audio_tel_.turbo_hybrid = pr.turbo_hybrid;
    audio_tel_.active_gear = gear;
    audio_tel_.clutch_engaged = (gear > 0) ? static_cast<float>(clutch) : 0.0f;
    audio_tel_.drive_load_norm = static_cast<float>(std::clamp(std::abs(last_drive_load_nm_) / 420.0, 0.0, 1.5));

    auto t1 = std::chrono::steady_clock::now();
    double compute_s = std::chrono::duration<double>(t1 - t0).count();
    double raw_rt_dt = std::clamp((sim_dt / std::max(compute_s, 1e-4)) * 100.0, 0.0, 100.0);
    rt_dt_pct = 0.92 * rt_dt_pct + 0.08 * raw_rt_dt;
}

} // namespace mf
