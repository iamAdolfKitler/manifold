#pragma once

#include "nogravity/thermo/engine_sim.hpp"
#include <array>
#include <string>
#include <vector>

namespace mf {

struct EnginePreset {
    std::string id;
    std::string pill_label;
    std::string short_name;
    std::string full_title;
    std::string config_label;
    nogravity::EngineSpec spec;
    double starter_torque_nm = 26.0;
    double idle_throttle = 0.095;
    double idle_rpm = 900.0;
    double dyno_min_rpm = 1500.0;
    double default_spark_deg = 24.0;
    std::vector<int> firing_order; // 1-based cylinder firing sequence

    // Per-engine matched drivetrain & chassis parameters (Neutral + 6..8 gears)
    int num_gears = 6;
    std::array<double, 9> gear_ratios = {0.0, 3.45, 2.08, 1.42, 1.06, 0.84, 0.68, 0.0, 0.0};
    double final_drive = 3.73;
    double wheel_radius_m = 0.33;
    double vehicle_mass_kg = 1420.0;
    double drag_area_cda = 0.68;       // Cd * frontal area (m^2)
    double clutch_max_torque_nm = 1200.0;
    double speed_dial_max_mph = 180.0;

    // Special acoustic hardware traits
    bool straight_cut_gears = false;
    double gear_whine_gain = 0.0;
    bool turbo_hybrid = false;
};

const std::vector<EnginePreset>& get_engine_presets();

} // namespace mf
