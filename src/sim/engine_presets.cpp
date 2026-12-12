#include "sim/engine_presets.hpp"

namespace mf {

const std::vector<EnginePreset>& get_engine_presets() {
    static const std::vector<EnginePreset> presets = []() {
        std::vector<EnginePreset> list;

        // 1. 2.0L DOHC Inline-4 (High-revving NA sport engine)
        {
            EnginePreset p;
            p.id = "i4_2000";
            p.pill_label = "I4";
            p.short_name = "2.0L I4";
            p.full_title = "2.0L DOHC INLINE-4";
            p.config_label = "4-CYL INLINE";
            p.spec.num_cylinders = 4;
            p.spec.bore_m = 0.086;
            p.spec.stroke_m = 0.086;
            p.spec.conrod_length_m = 0.145;
            p.spec.compression_ratio = 11.2;
            p.spec.piston_recip_mass_kg = 0.36;
            p.spec.flywheel_inertia_kgm2 = 0.085;
            p.spec.intake_valve_area_m2 = 0.00155;
            p.spec.exhaust_valve_area_m2 = 0.00125;
            p.spec.max_throttle_area_m2 = 0.0030;
            p.spec.redline_rpm = 7800.0;
            p.spec.crank_phase_deg = {0.0, 540.0, 180.0, 360.0}; // 1-3-4-2
            p.spec.bank_angle_deg = {0.0, 0.0, 0.0, 0.0};
            p.firing_order = {1, 3, 4, 2};
            p.starter_torque_nm = 280.0;
            p.idle_throttle = 0.085;
            p.default_spark_deg = 24.0;
            // Lightweight Sport Roadster / Hot-Hatch Close-Ratio 6-Speed
            p.gear_ratios = {0.0, 3.26, 2.13, 1.51, 1.14, 0.92, 0.76};
            p.final_drive = 4.30;
            p.wheel_radius_m = 0.315;
            p.vehicle_mass_kg = 1160.0;
            p.drag_area_cda = 0.62;
            p.clutch_max_torque_nm = 900.0;
            p.speed_dial_max_mph = 170.0;
            list.push_back(p);
        }

        // 2. 2.5L Turbo Boxer Flat-4 (180-deg horizontally opposed)
        {
            EnginePreset p;
            p.id = "boxer_2500";
            p.pill_label = "B4";
            p.short_name = "2.5L BOXER-4";
            p.full_title = "2.5L BOXER FLAT-4";
            p.config_label = "4-CYL 180 BOXER";
            p.spec.num_cylinders = 4;
            p.spec.bore_m = 0.0995;
            p.spec.stroke_m = 0.079;
            p.spec.conrod_length_m = 0.130;
            p.spec.compression_ratio = 9.5;
            p.spec.piston_recip_mass_kg = 0.40;
            p.spec.flywheel_inertia_kgm2 = 0.105;
            p.spec.intake_valve_area_m2 = 0.00185;
            p.spec.exhaust_valve_area_m2 = 0.00145;
            p.spec.max_throttle_area_m2 = 0.0038;
            p.spec.ambient_pressure_pa = 128000.0; // mild street boost feel
            p.spec.redline_rpm = 7200.0;
            p.spec.crank_phase_deg = {0.0, 540.0, 360.0, 180.0}; // 1-3-2-4
            p.spec.bank_angle_deg = {-90.0, 90.0, -90.0, 90.0};
            p.firing_order = {1, 3, 2, 4};
            p.starter_torque_nm = 340.0;
            p.idle_throttle = 0.075;
            p.default_spark_deg = 21.0;
            // AWD Rally Twin-Scroll 6-Speed
            p.gear_ratios = {0.0, 3.63, 2.37, 1.76, 1.34, 0.97, 0.75};
            p.final_drive = 3.90;
            p.wheel_radius_m = 0.325;
            p.vehicle_mass_kg = 1440.0;
            p.drag_area_cda = 0.72;
            p.clutch_max_torque_nm = 1100.0;
            p.speed_dial_max_mph = 180.0;
            list.push_back(p);
        }

        // 3. 3.0L 60-deg Twin-Cam V6
        {
            EnginePreset p;
            p.id = "v6_3000";
            p.pill_label = "V6";
            p.short_name = "3.0L V6";
            p.full_title = "3.0L 60-DEG TWIN-CAM V6";
            p.config_label = "6-CYL 60 VEE";
            p.spec.num_cylinders = 6;
            p.spec.bore_m = 0.089;
            p.spec.stroke_m = 0.0803;
            p.spec.conrod_length_m = 0.142;
            p.spec.compression_ratio = 11.4;
            p.spec.piston_recip_mass_kg = 0.37;
            p.spec.flywheel_inertia_kgm2 = 0.105;
            p.spec.intake_valve_area_m2 = 0.0016;
            p.spec.exhaust_valve_area_m2 = 0.0013;
            p.spec.intake_plenum_vol_m3 = 0.0052;
            p.spec.max_throttle_area_m2 = 0.0044;
            p.spec.redline_rpm = 8200.0;
            p.spec.crank_phase_deg = {0.0, 600.0, 480.0, 360.0, 240.0, 120.0}; // 1-6-5-4-3-2 / 1-2-3-4-5-6
            p.spec.bank_angle_deg = {-30.0, 30.0, -30.0, 30.0, -30.0, 30.0};
            p.firing_order = {1, 6, 5, 4, 3, 2};
            p.starter_torque_nm = 380.0;
            p.idle_throttle = 0.080;
            // GT Sports Coupe 6-Speed
            p.gear_ratios = {0.0, 3.35, 2.06, 1.44, 1.08, 0.86, 0.69};
            p.final_drive = 3.73;
            p.wheel_radius_m = 0.33;
            p.vehicle_mass_kg = 1480.0;
            p.drag_area_cda = 0.64;
            p.clutch_max_torque_nm = 1250.0;
            p.speed_dial_max_mph = 190.0;
            list.push_back(p);
        }

        // 4. 5.2L 90-deg Crossplane V8
        {
            EnginePreset p;
            p.id = "v8_5200";
            p.pill_label = "V8";
            p.short_name = "5.2L V8";
            p.full_title = "5.2L CROSSPLANE V8";
            p.config_label = "8-CYL 90 VEE";
            p.spec.num_cylinders = 8;
            p.spec.bore_m = 0.094;
            p.spec.stroke_m = 0.093;
            p.spec.conrod_length_m = 0.155;
            p.spec.compression_ratio = 11.2;
            p.spec.piston_recip_mass_kg = 0.39;
            p.spec.flywheel_inertia_kgm2 = 0.135;
            p.spec.intake_valve_area_m2 = 0.0019;
            p.spec.exhaust_valve_area_m2 = 0.0015;
            p.spec.intake_plenum_vol_m3 = 0.0075;
            p.spec.max_throttle_area_m2 = 0.0062;
            p.spec.redline_rpm = 8000.0;
            // Shared 4-throw crossplane pins (-45L/+45R => 90 deg firing split)
            p.spec.crank_phase_deg = {0.0, 630.0, 450.0, 540.0, 180.0, 270.0, 90.0, 360.0};
            p.spec.bank_angle_deg = {-45.0, 45.0, -45.0, 45.0, -45.0, 45.0, -45.0, 45.0};
            p.firing_order = {1, 7, 5, 6, 8, 3, 4, 2};
            p.starter_torque_nm = 520.0;
            p.idle_throttle = 0.075;
            p.idle_rpm = 750.0;
            // Long-Legged Muscle / V8 Tremec 6-Speed (tall 6th overdrive)
            p.gear_ratios = {0.0, 2.97, 2.10, 1.46, 1.00, 0.74, 0.50};
            p.final_drive = 3.55;
            p.wheel_radius_m = 0.34;
            p.vehicle_mass_kg = 1650.0;
            p.drag_area_cda = 0.73;
            p.clutch_max_torque_nm = 1650.0;
            p.speed_dial_max_mph = 200.0;
            list.push_back(p);
        }

        // 5. 3.0L 72-deg F1 V10 (High-revving short-stroke screamer)
        {
            EnginePreset p;
            p.id = "v10_f1";
            p.pill_label = "V10";
            p.short_name = "3.0L V10";
            p.full_title = "3.0L 72-DEG F1 V10";
            p.config_label = "10-CYL 72 F1 VEE";
            p.spec.num_cylinders = 10;
            p.spec.bore_m = 0.095;
            p.spec.stroke_m = 0.0423;
            p.spec.conrod_length_m = 0.106;
            p.spec.compression_ratio = 12.8;
            p.spec.piston_recip_mass_kg = 0.24;
            p.spec.flywheel_inertia_kgm2 = 0.055;
            p.spec.intake_valve_area_m2 = 0.00175;
            p.spec.exhaust_valve_area_m2 = 0.00145;
            p.spec.intake_open_deg = -25.0;
            p.spec.intake_close_deg = 248.0;
            p.spec.exhaust_open_deg = 472.0;
            p.spec.exhaust_close_deg = 745.0;
            p.spec.intake_plenum_vol_m3 = 0.0060;
            p.spec.max_throttle_area_m2 = 0.0075;
            p.spec.burn_duration_deg = 40.0;
            p.spec.redline_rpm = 12500.0;
            // 5 shared crankpins spaced 144 deg => even 72-deg firing spacing!
            p.spec.crank_phase_deg = {0.0, 648.0, 576.0, 504.0, 432.0, 360.0, 288.0, 216.0, 144.0, 72.0};
            p.spec.bank_angle_deg = {-36.0, 36.0, -36.0, 36.0, -36.0, 36.0, -36.0, 36.0, -36.0, 36.0};
            p.firing_order = {1, 10, 9, 8, 7, 6, 5, 4, 3, 2};
            p.starter_torque_nm = 420.0;
            p.idle_throttle = 0.090;
            p.idle_rpm = 1800.0;
            p.default_spark_deg = 30.0;
            // F1 Ultralight Carbon Chassis + Close-Ratio Sequential 6-Speed (12,500 RPM tuned)
            p.gear_ratios = {0.0, 2.68, 2.02, 1.62, 1.35, 1.16, 1.02};
            p.final_drive = 4.65;
            p.wheel_radius_m = 0.33;
            p.vehicle_mass_kg = 640.0;
            p.drag_area_cda = 0.96;
            p.clutch_max_torque_nm = 1500.0;
            p.speed_dial_max_mph = 240.0;
            list.push_back(p);
        }

        // 6. 6.2L 60-deg Exotic V12
        {
            EnginePreset p;
            p.id = "v12_6200";
            p.pill_label = "V12";
            p.short_name = "6.2L V12";
            p.full_title = "6.2L 60-DEG EXOTIC V12";
            p.config_label = "12-CYL 60 VEE";
            p.spec.num_cylinders = 12;
            p.spec.bore_m = 0.091;
            p.spec.stroke_m = 0.0795;
            p.spec.conrod_length_m = 0.145;
            p.spec.compression_ratio = 12.0;
            p.spec.piston_recip_mass_kg = 0.34;
            p.spec.flywheel_inertia_kgm2 = 0.125;
            p.spec.intake_valve_area_m2 = 0.0018;
            p.spec.exhaust_valve_area_m2 = 0.00145;
            p.spec.intake_plenum_vol_m3 = 0.0090;
            p.spec.max_throttle_area_m2 = 0.0082;
            p.spec.redline_rpm = 9200.0;
            p.spec.crank_phase_deg = {0.0, 660.0, 600.0, 540.0, 480.0, 420.0, 360.0, 300.0, 240.0, 180.0, 120.0, 60.0};
            p.spec.bank_angle_deg = {-30.0, 30.0, -30.0, 30.0, -30.0, 30.0, -30.0, 30.0, -30.0, 30.0, -30.0, 30.0};
            p.firing_order = {1, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2};
            p.starter_torque_nm = 580.0;
            p.idle_throttle = 0.075;
            p.idle_rpm = 850.0;
            p.default_spark_deg = 26.0;
            // Exotic V12 Supercar 6-Speed Transaxle (crisp high-clamp clutch)
            p.gear_ratios = {0.0, 3.09, 2.19, 1.63, 1.29, 1.03, 0.84};
            p.final_drive = 3.42;
            p.wheel_radius_m = 0.34;
            p.vehicle_mass_kg = 1520.0;
            p.drag_area_cda = 0.63;
            p.clutch_max_torque_nm = 2000.0;
            p.speed_dial_max_mph = 240.0;
            list.push_back(p);
        }

        // 7. Lexus LFA 4.8L 1LR-GUE 72-deg V10 (Yamaha-tuned 9,500 RPM screaming icon)
        {
            EnginePreset p;
            p.id = "v10_lfa";
            p.pill_label = "LFA";
            p.short_name = "4.8L LFA V10";
            p.full_title = "LEXUS LFA // 4.8L 1LR-GUE V10";
            p.config_label = "10-CYL 72 VEE";
            p.spec.num_cylinders = 10;
            p.spec.bore_m = 0.088;
            p.spec.stroke_m = 0.079;
            p.spec.conrod_length_m = 0.138;
            p.spec.compression_ratio = 12.0;
            p.spec.piston_recip_mass_kg = 0.29;
            p.spec.flywheel_inertia_kgm2 = 0.062; // Legendary fast-revving LFA flywheel
            p.spec.intake_valve_area_m2 = 0.0020;
            p.spec.exhaust_valve_area_m2 = 0.00165;
            p.spec.intake_open_deg = -18.0;
            p.spec.intake_close_deg = 240.0;
            p.spec.exhaust_open_deg = 480.0;
            p.spec.exhaust_close_deg = 740.0;
            p.spec.intake_plenum_vol_m3 = 0.0078;
            p.spec.max_throttle_area_m2 = 0.0085;
            p.spec.burn_duration_deg = 42.0;
            p.spec.redline_rpm = 9500.0;
            p.spec.crank_phase_deg = {0.0, 648.0, 576.0, 504.0, 432.0, 360.0, 288.0, 216.0, 144.0, 72.0};
            p.spec.bank_angle_deg = {-36.0, 36.0, -36.0, 36.0, -36.0, 36.0, -36.0, 36.0, -36.0, 36.0};
            p.firing_order = {1, 10, 9, 8, 7, 6, 5, 4, 3, 2};
            p.starter_torque_nm = 520.0;
            p.idle_throttle = 0.080;
            p.idle_rpm = 900.0;
            p.default_spark_deg = 28.0;
            // Aisin 6-Speed Automated Sequential Gearbox
            p.gear_ratios = {0.0, 3.23, 2.19, 1.61, 1.23, 0.97, 0.79};
            p.final_drive = 3.42;
            p.wheel_radius_m = 0.335;
            p.vehicle_mass_kg = 1480.0;
            p.drag_area_cda = 0.60;
            p.clutch_max_torque_nm = 1750.0;
            p.speed_dial_max_mph = 220.0;
            list.push_back(p);
        }

        // 8. Porsche 911 GT3 RS (992) 4.0L Naturally Aspirated Flat-6 (9,000 RPM)
        {
            EnginePreset p;
            p.id = "flat6_gt3rs";
            p.pill_label = "GT3";
            p.short_name = "4.0L GT3 RS";
            p.full_title = "911 GT3 RS // 4.0L NA FLAT-6";
            p.config_label = "6-CYL 180 FLAT";
            p.spec.num_cylinders = 6;
            p.spec.bore_m = 0.102;
            p.spec.stroke_m = 0.0815;
            p.spec.conrod_length_m = 0.146;
            p.spec.compression_ratio = 13.3;
            p.spec.piston_recip_mass_kg = 0.33;
            p.spec.flywheel_inertia_kgm2 = 0.118; // Motorsport crank + single-mass flywheel & clutch inertia
            p.spec.intake_valve_area_m2 = 0.00215;
            p.spec.exhaust_valve_area_m2 = 0.00175;
            p.spec.intake_open_deg = -16.0;
            p.spec.intake_close_deg = 238.0;
            p.spec.exhaust_open_deg = 482.0;
            p.spec.exhaust_close_deg = 738.0;
            p.spec.intake_plenum_vol_m3 = 0.0068;
            p.spec.max_throttle_area_m2 = 0.0074;
            p.spec.burn_duration_deg = 43.0;
            p.spec.redline_rpm = 9000.0;
            p.spec.crank_phase_deg = {0.0, 600.0, 480.0, 360.0, 240.0, 120.0};
            p.spec.bank_angle_deg = {-90.0, 90.0, -90.0, 90.0, -90.0, 90.0};
            p.firing_order = {1, 6, 5, 4, 3, 2};
            p.starter_torque_nm = 460.0;
            p.idle_throttle = 0.086;
            p.idle_rpm = 1000.0;
            p.default_spark_deg = 26.0;
            // Close-Ratio Track PDK Gearset + High Aero Swan-Neck Wing Drag
            p.gear_ratios = {0.0, 3.75, 2.38, 1.72, 1.34, 1.11, 0.94};
            p.final_drive = 4.19;
            p.wheel_radius_m = 0.335;
            p.vehicle_mass_kg = 1450.0;
            p.drag_area_cda = 0.92;
            p.clutch_max_torque_nm = 1650.0;
            p.speed_dial_max_mph = 200.0;
            list.push_back(p);
        }

        // 9. Porsche 911 GT3 RS Cup/Race 4.0L Flat-6 with Straight-Cut Sequential Gearbox
        {
            EnginePreset p;
            p.id = "flat6_gt3rs_seq";
            p.pill_label = "GT3R";
            p.short_name = "4.0L GT3-SEQ";
            p.full_title = "911 GT3 RS // STRAIGHT-CUT SEQ";
            p.config_label = "6-CYL 180 FLAT";
            p.spec.num_cylinders = 6;
            p.spec.bore_m = 0.102;
            p.spec.stroke_m = 0.0815;
            p.spec.conrod_length_m = 0.146;
            p.spec.compression_ratio = 13.3;
            p.spec.piston_recip_mass_kg = 0.33;
            p.spec.flywheel_inertia_kgm2 = 0.115;
            p.spec.intake_valve_area_m2 = 0.00215;
            p.spec.exhaust_valve_area_m2 = 0.00175;
            p.spec.intake_open_deg = -16.0;
            p.spec.intake_close_deg = 238.0;
            p.spec.exhaust_open_deg = 482.0;
            p.spec.exhaust_close_deg = 738.0;
            p.spec.intake_plenum_vol_m3 = 0.0068;
            p.spec.max_throttle_area_m2 = 0.0074;
            p.spec.burn_duration_deg = 43.0;
            p.spec.redline_rpm = 9000.0;
            p.spec.crank_phase_deg = {0.0, 600.0, 480.0, 360.0, 240.0, 120.0};
            p.spec.bank_angle_deg = {-90.0, 90.0, -90.0, 90.0, -90.0, 90.0};
            p.firing_order = {1, 6, 5, 4, 3, 2};
            p.starter_torque_nm = 460.0;
            p.idle_throttle = 0.090;
            p.idle_rpm = 1100.0;
            p.default_spark_deg = 26.0;
            // Motorsport 6-Speed Dog-Ring Straight-Cut Sequential
            p.num_gears = 6;
            p.gear_ratios = {0.0, 3.18, 2.24, 1.72, 1.38, 1.15, 0.96, 0.0, 0.0};
            p.final_drive = 4.10;
            p.wheel_radius_m = 0.335;
            p.vehicle_mass_kg = 1290.0;
            p.drag_area_cda = 0.96;
            p.clutch_max_torque_nm = 1750.0;
            p.speed_dial_max_mph = 200.0;
            p.straight_cut_gears = true;
            p.gear_whine_gain = 1.0;
            list.push_back(p);
        }

        // 10. Honda RA620H 1.6L 90-deg F1 V6 Turbo Hybrid (8-Speed Seamless Sequential)
        {
            EnginePreset p;
            p.id = "v6_ra620h";
            p.pill_label = "F1-H";
            p.short_name = "RA620H V6T";
            p.full_title = "HONDA RA620H // 1.6L V6 TURBO";
            p.config_label = "6-CYL 90 VEE TURBO";
            p.spec.num_cylinders = 6;
            p.spec.bore_m = 0.080;
            p.spec.stroke_m = 0.053;
            p.spec.conrod_length_m = 0.102;
            p.spec.compression_ratio = 12.5;
            p.spec.piston_recip_mass_kg = 0.21;
            p.spec.flywheel_inertia_kgm2 = 0.068;
            p.spec.intake_valve_area_m2 = 0.0017;
            p.spec.exhaust_valve_area_m2 = 0.0014;
            p.spec.intake_open_deg = -22.0;
            p.spec.intake_close_deg = 242.0;
            p.spec.exhaust_open_deg = 474.0;
            p.spec.exhaust_close_deg = 742.0;
            p.spec.intake_plenum_vol_m3 = 0.0046;
            p.spec.max_throttle_area_m2 = 0.0062;
            p.spec.ambient_pressure_pa = 310000.0; // F1 high-boost turbo plenum (~2.1 bar relative boost)
            p.spec.burn_duration_deg = 36.0;
            p.spec.redline_rpm = 13500.0;
            p.spec.crank_phase_deg = {0.0, 600.0, 480.0, 360.0, 240.0, 120.0};
            p.spec.bank_angle_deg = {-45.0, 45.0, -45.0, 45.0, -45.0, 45.0};
            p.firing_order = {1, 6, 5, 4, 3, 2};
            p.starter_torque_nm = 260.0;
            p.idle_throttle = 0.080;
            p.idle_rpm = 3200.0;
            p.default_spark_deg = 28.0;
            // F1 8-Speed Carbon Seamless-Shift Gearbox
            p.num_gears = 8;
            p.gear_ratios = {0.0, 3.15, 2.52, 2.08, 1.76, 1.52, 1.33, 1.18, 1.06};
            p.final_drive = 4.25;
            p.wheel_radius_m = 0.36;
            p.vehicle_mass_kg = 746.0;
            p.drag_area_cda = 1.05;
            p.clutch_max_torque_nm = 1650.0;
            p.speed_dial_max_mph = 235.0;
            p.straight_cut_gears = true;
            p.gear_whine_gain = 0.42;
            p.turbo_hybrid = true;
            list.push_back(p);
        }

        // 11. Ferrari 12Cilindri 6.5L 65-deg F140HD V12 (9,500 RPM, 8-Speed DCT)
        {
            EnginePreset p;
            p.id = "v12_12cilindri";
            p.pill_label = "12C";
            p.short_name = "6.5L 12CILINDRI";
            p.full_title = "FERRARI 12CILINDRI // 6.5L V12";
            p.config_label = "12-CYL 65 VEE";
            p.spec.num_cylinders = 12;
            p.spec.bore_m = 0.094;
            p.spec.stroke_m = 0.078;
            p.spec.conrod_length_m = 0.142;
            p.spec.compression_ratio = 13.5;
            p.spec.piston_recip_mass_kg = 0.31;
            p.spec.flywheel_inertia_kgm2 = 0.135;
            p.spec.intake_valve_area_m2 = 0.0021;
            p.spec.exhaust_valve_area_m2 = 0.00175;
            p.spec.intake_open_deg = -22.0;
            p.spec.intake_close_deg = 245.0;
            p.spec.exhaust_open_deg = 478.0;
            p.spec.exhaust_close_deg = 742.0;
            p.spec.intake_plenum_vol_m3 = 0.0105;
            p.spec.max_throttle_area_m2 = 0.0095;
            p.spec.redline_rpm = 9500.0;
            p.spec.crank_phase_deg = {0.0, 660.0, 600.0, 540.0, 480.0, 420.0, 360.0, 300.0, 240.0, 180.0, 120.0, 60.0};
            p.spec.bank_angle_deg = {-32.5, 32.5, -32.5, 32.5, -32.5, 32.5, -32.5, 32.5, -32.5, 32.5, -32.5, 32.5};
            p.firing_order = {1, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2};
            p.starter_torque_nm = 620.0;
            p.idle_throttle = 0.075;
            p.idle_rpm = 850.0;
            p.default_spark_deg = 27.0;
            // Maranello 8-Speed F1 DCT
            p.num_gears = 8;
            p.gear_ratios = {0.0, 3.82, 2.74, 2.08, 1.63, 1.32, 1.08, 0.90, 0.74};
            p.final_drive = 3.44;
            p.wheel_radius_m = 0.35;
            p.vehicle_mass_kg = 1560.0;
            p.drag_area_cda = 0.62;
            p.clutch_max_torque_nm = 2150.0;
            p.speed_dial_max_mph = 230.0;
            list.push_back(p);
        }

        // 12. Cadillac V-Series.R Hypercar 5.5L LMC55R Crossplane V8 (7-Speed Xtrac)
        {
            EnginePreset p;
            p.id = "v8_cadillac_lmh";
            p.pill_label = "CADI";
            p.short_name = "5.5L CADI V8";
            p.full_title = "CADILLAC V-SERIES.R // 5.5L V8";
            p.config_label = "8-CYL 90 LMDH VEE";
            p.spec.num_cylinders = 8;
            p.spec.bore_m = 0.096;
            p.spec.stroke_m = 0.095;
            p.spec.conrod_length_m = 0.152;
            p.spec.compression_ratio = 12.2;
            p.spec.piston_recip_mass_kg = 0.34;
            p.spec.flywheel_inertia_kgm2 = 0.115;
            p.spec.intake_valve_area_m2 = 0.00205;
            p.spec.exhaust_valve_area_m2 = 0.00165;
            p.spec.intake_open_deg = -16.0;
            p.spec.intake_close_deg = 238.0;
            p.spec.exhaust_open_deg = 484.0;
            p.spec.exhaust_close_deg = 738.0;
            p.spec.intake_plenum_vol_m3 = 0.0082;
            p.spec.max_throttle_area_m2 = 0.0072;
            p.spec.redline_rpm = 8800.0;
            p.spec.crank_phase_deg = {0.0, 630.0, 450.0, 540.0, 180.0, 270.0, 90.0, 360.0};
            p.spec.bank_angle_deg = {-45.0, 45.0, -45.0, 45.0, -45.0, 45.0, -45.0, 45.0};
            p.firing_order = {1, 7, 5, 6, 8, 3, 4, 2};
            p.starter_torque_nm = 540.0;
            p.idle_throttle = 0.082;
            p.idle_rpm = 950.0;
            p.default_spark_deg = 25.0;
            // Xtrac P1359 7-Speed Endurance Sequential
            p.num_gears = 7;
            p.gear_ratios = {0.0, 2.95, 2.28, 1.82, 1.49, 1.24, 1.05, 0.90, 0.0};
            p.final_drive = 3.35;
            p.wheel_radius_m = 0.355;
            p.vehicle_mass_kg = 1030.0;
            p.drag_area_cda = 0.88;
            p.clutch_max_torque_nm = 1950.0;
            p.speed_dial_max_mph = 225.0;
            p.straight_cut_gears = true;
            p.gear_whine_gain = 0.55;
            list.push_back(p);
        }

        // 13. Ford Coyote 5.4L Hypercar / GT3 Crossplane DOHC V8 (6-Speed Transaxle)
        {
            EnginePreset p;
            p.id = "v8_ford_coyote";
            p.pill_label = "COY";
            p.short_name = "5.4L COYOTE V8";
            p.full_title = "FORD COYOTE // 5.4L RACE V8";
            p.config_label = "8-CYL 90 COYOTE";
            p.spec.num_cylinders = 8;
            p.spec.bore_m = 0.093;
            p.spec.stroke_m = 0.099;
            p.spec.conrod_length_m = 0.154;
            p.spec.compression_ratio = 12.0;
            p.spec.piston_recip_mass_kg = 0.36;
            p.spec.flywheel_inertia_kgm2 = 0.122;
            p.spec.intake_valve_area_m2 = 0.0020;
            p.spec.exhaust_valve_area_m2 = 0.0016;
            p.spec.intake_plenum_vol_m3 = 0.0078;
            p.spec.max_throttle_area_m2 = 0.0068;
            p.spec.redline_rpm = 8200.0;
            p.spec.crank_phase_deg = {0.0, 630.0, 450.0, 540.0, 180.0, 270.0, 90.0, 360.0};
            p.spec.bank_angle_deg = {-45.0, 45.0, -45.0, 45.0, -45.0, 45.0, -45.0, 45.0};
            p.firing_order = {1, 7, 5, 6, 8, 3, 4, 2};
            p.starter_torque_nm = 530.0;
            p.idle_throttle = 0.080;
            p.idle_rpm = 850.0;
            p.default_spark_deg = 25.0;
            // Transaxle 6-Speed Endurance Race Sequential
            p.num_gears = 6;
            p.gear_ratios = {0.0, 3.05, 2.24, 1.72, 1.36, 1.11, 0.92, 0.0, 0.0};
            p.final_drive = 3.62;
            p.wheel_radius_m = 0.34;
            p.vehicle_mass_kg = 1120.0;
            p.drag_area_cda = 0.84;
            p.clutch_max_torque_nm = 1850.0;
            p.speed_dial_max_mph = 210.0;
            p.straight_cut_gears = true;
            p.gear_whine_gain = 0.35;
            list.push_back(p);
        }

        return list;
    }();
    return presets;
}

} // namespace mf
