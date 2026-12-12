#pragma once

#include "nogravity/thermo/engine_sim.hpp"
#include "sim/audio_synth.hpp"
#include "sim/engine_presets.hpp"
#include <array>
#include <memory>
#include <vector>

namespace mf {

struct PVPoint {
    float vol_cm3 = 0.0f;
    float pressure_bar = 1.0f;
};

struct DynoBin {
    float rpm = 0.0f;
    float torque_nm = 0.0f;
    float power_kw = 0.0f;
    bool recorded = false;
};

class ManifoldSession {
public:
    ManifoldSession();

    void select_preset(int idx, bool auto_start = true);
    void reset(bool running = true);
    void update(float frame_dt);

    // Trigger automatic full-throttle dyno pull from dyno_min_rpm to redline
    void start_dyno_sweep();

    int preset_index() const { return preset_idx_; }
    const EnginePreset& preset() const { return get_engine_presets()[static_cast<std::size_t>(preset_idx_)]; }
    const nogravity::EngineSimulator& engine() const { return *engine_; }

    // Interactive Controls
    bool ignition_on = true;
    bool starter_on = false;
    bool dyno_on = false;
    bool dyno_hold = false;
    bool dyno_sweeping = false;
    double dyno_target_rpm = 3500.0;
    double throttle = 0.0;          // [0, 1] resting closed pedal
    double spark_advance_deg = 24.0;
    double clutch = 1.0;            // 1.0 = engaged (connected), 0.0 = disengaged
    int gear = 0;                   // 0 = N, 1..6 = forward gears
    double sim_speed_mult = 1.0;    // slow-motion / real-time dial [0.05..1.5]
    bool view_all_cylinders = false;
    bool dfco_active = false;       // ECU deceleration fuel cut-off

    AudioMixerParams audio_params{};

    // Live Derived Metrics
    double vehicle_speed_ms = 0.0;
    double fuel_consumed_l = 0.0;
    double inst_afr = 14.7;
    double ex_o2_norm = 0.02;
    double air_scfm = 0.0;
    double rt_dt_pct = 100.0;

    // Live Telemetry & Plot Buffers
    const std::vector<float>& exhaust_flow_hist() const { return exh_hist_; }
    const std::vector<float>& intake_flow_hist() const { return int_hist_; }
    const std::vector<PVPoint>& pv_loop() const { return pv_display_; }
    const std::vector<float>& cyl_pressure_720() const { return cyl0_p_720_; }
    const std::vector<float>& cyl_temp_720() const { return cyl0_t_720_; }
    const std::vector<DynoBin>& dyno_curve() const { return dyno_bins_; }
    const std::array<float, 12>& cyl_fire_glow() const { return fire_glow_; }
    const AudioFrameTelemetry& audio_telemetry() const { return audio_tel_; }

private:
    int preset_idx_ = 0;
    std::unique_ptr<nogravity::EngineSimulator> engine_;

    std::vector<float> exh_hist_;
    std::vector<float> int_hist_;
    std::vector<PVPoint> pv_building_;
    std::vector<PVPoint> pv_display_;
    double last_cyl0_deg_ = 0.0;

    std::vector<float> cyl0_p_720_;
    std::vector<float> cyl0_t_720_;
    std::vector<DynoBin> dyno_bins_;
    std::array<float, 12> fire_glow_{};
    double last_drive_load_nm_ = 0.0;
    AudioFrameTelemetry audio_tel_{};
};

} // namespace mf
