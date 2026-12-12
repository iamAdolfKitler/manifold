#include "ui/cockpit_ui.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace mf {

namespace {

inline bool pt_in(float mx, float my, float x, float y, float w, float h) {
    return mx >= x && mx <= (x + w) && my >= y && my <= (y + h);
}

// Template 1: Carbon Motorsport (GT3 / Pit-Wall) Responsive Layout
struct CarbonGrid {
    float W, H;
    float g = 6.0f;

    // Top Header Bar
    float hx = 6.0f, hy = 6.0f, hw, hh = 52.0f;

    // Middle Deck Vertical Bounds
    float my0, mh;
    // Left Rail: Engines + Controls/Gearbox + Audio/Sim Mixer
    float lx = 6.0f, lw;
    float ly_eng, lh_eng;
    float ly_ctrl, lh_ctrl;
    float ly_mix, lh_mix;

    // Center Hero Engine Cutaway Bay + Firing/Exhaust Strip
    float cx, cw;
    float cy_bay, ch_bay;
    float cy_strip, ch_strip;

    // Right Column: Twin Gauges + Pedals + Telemetry Bars
    float rx, rw;
    float ry_dial, rh_dial;
    float ry_ped, rh_ped;
    float ry_met, rh_met;

    // Bottom Full-Width 4-Panel Telemetry Dock
    float bx = 6.0f, by, bw, bh;

    explicit CarbonGrid(float w, float h) : W(w), H(h) {
        hw = W - 2.0f * g;
        bh = std::clamp(std::round(H * 0.215f), 152.0f, 198.0f);
        by = H - bh - g;
        bw = hw;

        my0 = hy + hh + g;
        mh = by - my0 - g;

        lw = std::clamp(std::round(W * 0.198f), 255.0f, 305.0f);
        rw = std::clamp(std::round(W * 0.198f), 255.0f, 305.0f);
        cx = lx + lw + g;
        cw = W - lw - rw - 4.0f * g;
        rx = cx + cw + g;

        // Left Rail subdivisions
        lh_eng  = std::round(mh * 0.435f); ly_eng  = my0;
        lh_ctrl = std::round(mh * 0.215f); ly_ctrl = ly_eng + lh_eng + g;
        ly_mix  = ly_ctrl + lh_ctrl + g;
        lh_mix  = (my0 + mh) - ly_mix;

        // Center Hero subdivisions
        ch_strip = std::clamp(std::round(mh * 0.185f), 94.0f, 122.0f);
        ch_bay   = mh - ch_strip - g;
        cy_bay   = my0;
        cy_strip = cy_bay + ch_bay + g;

        // Right Column subdivisions
        rh_dial = std::round(mh * 0.285f); ry_dial = my0;
        rh_ped  = std::round(mh * 0.340f); ry_ped  = ry_dial + rh_dial + g;
        ry_met  = ry_ped + rh_ped + g;
        rh_met  = (my0 + mh) - ry_met;
    }
};

// Carbon Motorsport Color Palette
const Color kBg{0.039f, 0.047f, 0.063f, 1.0f};      // #0A0C10
const Color kCard{0.067f, 0.082f, 0.114f, 1.0f};    // #11151D
const Color kBay{0.051f, 0.063f, 0.090f, 1.0f};     // #0D1017
const Color kBorder{0.137f, 0.161f, 0.212f, 1.0f};  // #232936
const Color kTrack{0.110f, 0.133f, 0.184f, 1.0f};   // #1C222F
const Color kTextHi{0.953f, 0.957f, 0.965f, 1.0f};  // #F3F4F6
const Color kTextDim{0.557f, 0.592f, 0.659f, 1.0f}; // #8E97A8
const Color kYellow{0.961f, 0.769f, 0.000f, 1.0f};  // #F5C400 GT3 Racing Yellow
const Color kCyan{0.220f, 0.741f, 0.973f, 1.0f};    // #38BDF8 Telemetry Cyan
const Color kRed{0.937f, 0.267f, 0.267f, 1.0f};     // #EF4444
const Color kGreen{0.133f, 0.773f, 0.369f, 1.0f};   // #22C55E
const Color kOrange{0.980f, 0.450f, 0.120f, 1.0f};  // Combustion accent

void draw_card(Canvas2D& c, float x, float y, float w, float h, const char* title = nullptr, Color fill = kCard) {
    c.fill_rect(x, y, w, h, fill, 4.0f);
    c.stroke_rect(x, y, w, h, kBorder, 1.0f, 4.0f);
    if (title) {
        c.text(x + 10.0f, y + 6.0f, title, 9.5f, kTextDim);
    }
}

void draw_btn(Canvas2D& c, float x, float y, float w, float h, const std::string& lbl, bool active, float hx, float hy, Color accent = kYellow) {
    bool hov = pt_in(hx, hy, x, y, w, h);
    Color bg = active ? Color{accent.r * 0.22f, accent.g * 0.22f, accent.b * 0.22f, 1.0f}
                      : (hov ? Color{0.13f, 0.16f, 0.22f, 1.0f} : Color{0.085f, 0.105f, 0.145f, 1.0f});
    Color bd = active ? accent : (hov ? kTextDim : kBorder);
    Color fg = active ? accent : kTextHi;
    c.fill_rect(x, y, w, h, bg, 3.0f);
    c.stroke_rect(x, y, w, h, bd, 1.0f, 3.0f);
    c.text_centered(x + 0.5f * w, y + 0.5f * (h - 9.0f), lbl, 9.0f, fg);
}

void draw_bar_meter(Canvas2D& c, float x, float y, float w, const char* label, const std::string& val, float frac, Color col) {
    c.text(x, y, label, 9.0f, kTextDim);
    c.text_right(x + w, y, val, 9.5f, kTextHi);
    float by = y + 14.0f;
    c.fill_rect(x, by, w, 5.0f, kTrack, 2.5f);
    float fw = std::clamp(frac, 0.0f, 1.0f) * w;
    if (fw > 1.0f) {
        c.fill_rect(x, by, fw, 5.0f, col, 2.5f);
    }
}

} // namespace

void CockpitUI::draw_dial(
    Canvas2D& c, float cx, float cy, float r, const char* title, const std::string& val_str,
    float norm_v, Color arc_col, float red_start)
{
    if (title && title[0] != '\0') {
        c.text_centered(cx, cy - r - 15.0f, title, 8.5f, kTextDim);
    }

    const float deg0 = 135.0f;
    const float deg1 = 405.0f;
    const float kDeg2Rad = 3.14159265f / 180.0f;
    norm_v = std::clamp(norm_v, 0.0f, 1.0f);

    c.stroke_arc(cx, cy, r * 0.88f, deg0, deg1, kTrack, 2.4f, 24);
    if (red_start < 1.0f) {
        float mid_d = deg0 + (deg1 - deg0) * red_start;
        float act_end = deg0 + (deg1 - deg0) * norm_v;
        if (act_end > deg0 + 1.0f) {
            c.stroke_arc(cx, cy, r * 0.88f, deg0, std::min(act_end, mid_d), arc_col, 2.6f, 18);
            if (act_end > mid_d) {
                c.stroke_arc(cx, cy, r * 0.88f, mid_d, act_end, kRed, 2.8f, 10);
            }
        }
        c.stroke_arc(cx, cy, r * 0.96f, mid_d, deg1, {kRed.r, kRed.g, kRed.b, 0.45f}, 1.4f, 8);
    } else {
        float val_d = deg0 + (deg1 - deg0) * norm_v;
        if (val_d > deg0 + 1.0f) {
            c.stroke_arc(cx, cy, r * 0.88f, deg0, val_d, arc_col, 2.6f, 18);
        }
    }

    const int n_ticks = 10;
    for (int t = 0; t <= n_ticks; ++t) {
        float ft = static_cast<float>(t) / n_ticks;
        float a = (deg0 + (deg1 - deg0) * ft) * kDeg2Rad;
        float r_in = (t % 2 == 0) ? (r * 0.67f) : (r * 0.76f);
        float r_out = r * 0.88f;
        Color tc = (ft >= red_start) ? kRed : ((t % 2 == 0) ? kTextHi : kTextDim);
        c.line(cx + r_in * std::cos(a), cy + r_in * std::sin(a),
               cx + r_out * std::cos(a), cy + r_out * std::sin(a), tc, (t % 2 == 0) ? 1.4f : 1.0f);
    }

    float na = (deg0 + (deg1 - deg0) * norm_v) * kDeg2Rad;
    c.line(cx - r * 0.14f * std::cos(na), cy - r * 0.14f * std::sin(na),
           cx + r * 0.76f * std::cos(na), cy + r * 0.76f * std::sin(na), kYellow, std::max(1.8f, r * 0.048f));
    c.fill_circle(cx, cy, std::max(2.4f, r * 0.075f), kTextHi);

    float val_pt = (r > 48.0f) ? 10.5f : (r > 28.0f ? 9.0f : 8.0f);
    c.text_centered(cx, cy + r * 0.74f, val_str, val_pt, kTextHi);
}

void CockpitUI::apply_drag(float mx, float my, float win_w, float win_h, ManifoldSession& s) {
    (void)mx;
    CarbonGrid G(win_w, win_h);
    float dy = drag_start_y_ - my;
    float dv = dy / 110.0f;

    switch (drag_) {
        case DragTarget::DialVol:      s.audio_params.master_vol = std::clamp(drag_start_val_ + dv, 0.0f, 1.0f); break;
        case DragTarget::DialConv:     s.audio_params.conv_resonance = std::clamp(drag_start_val_ + dv, 0.0f, 1.0f); break;
        case DragTarget::DialHfBoost:  s.audio_params.high_freq_boost = std::clamp(drag_start_val_ + dv, 0.0f, 1.0f); break;
        case DragTarget::DialLfCut:    s.audio_params.low_freq_cut = std::clamp(drag_start_val_ + dv, 0.0f, 1.0f); break;
        case DragTarget::DialHfCut:    s.audio_params.high_freq_cut = std::clamp(drag_start_val_ + dv, 0.0f, 0.96f); break;
        case DragTarget::DialLvl:      s.audio_params.output_level = std::clamp(drag_start_val_ + dv, 0.0f, 1.0f); break;
        case DragTarget::DialSimSpeed: s.sim_speed_mult = std::clamp<double>(drag_start_val_ + dv * 1.45f, 0.05, 1.5); break;
        case DragTarget::DialDynoRpm: {
            double max_r = s.preset().spec.redline_rpm;
            s.dyno_target_rpm = std::clamp<double>(drag_start_val_ + dv * max_r, 800.0, max_r);
            break;
        }
        case DragTarget::ThrottleSlider: {
            float top = G.ry_ped + 26.0f;
            float bot = G.ry_ped + G.rh_ped - 46.0f;
            s.throttle = std::clamp(static_cast<double>(bot - my) / std::max(1.0f, bot - top), 0.0, 1.0);
            s.dyno_sweeping = false;
            break;
        }
        case DragTarget::ClutchSlider: {
            float top = G.ry_ped + 26.0f;
            float bot = G.ry_ped + G.rh_ped - 46.0f;
            s.clutch = std::clamp(static_cast<double>(bot - my) / std::max(1.0f, bot - top), 0.0, 1.0);
            break;
        }
        default: break;
    }
}

bool CockpitUI::handle_mouse_down(float mx, float my, int button, float win_w, float win_h, ManifoldSession& s) {
    if (button != 1) return false;
    CarbonGrid G(win_w, win_h);

    // 1. Top Header Action Buttons (RESET, DYNO PULL, AUDIO ON/MUTED, VIEW: END/ALL)
    float bw = 74.0f;
    float bx_end = G.hx + G.hw - 8.0f;
    float by = G.hy + 14.0f;
    if (pt_in(mx, my, bx_end - bw, by, bw, 24.0f)) { s.view_all_cylinders = !s.view_all_cylinders; return true; }
    if (pt_in(mx, my, bx_end - 2.0f * bw - 5.0f, by, bw, 24.0f)) { s.audio_params.muted = !s.audio_params.muted; return true; }
    if (pt_in(mx, my, bx_end - 3.0f * bw - 10.0f, by, bw, 24.0f)) { s.start_dyno_sweep(); return true; }
    if (pt_in(mx, my, bx_end - 4.0f * bw - 15.0f, by, bw, 24.0f)) { s.reset(true); return true; }

    // 2. Left Rail Top: 13-Engine Grid Selector (2 cols x 7 rows)
    if (pt_in(mx, my, G.lx, G.ly_eng, G.lw, G.lh_eng)) {
        const auto& presets = get_engine_presets();
        float pad = 8.0f;
        float gx0 = G.lx + pad;
        float gy0 = G.ly_eng + 24.0f;
        float cw2 = (G.lw - 2.0f * pad - 5.0f) * 0.5f;
        float rh = (G.lh_eng - 30.0f - 6.0f * 4.0f) / 7.0f;
        for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
            int col = i % 2;
            int row = i / 2;
            float cx = gx0 + col * (cw2 + 5.0f);
            float cy = gy0 + row * (rh + 4.0f);
            if (pt_in(mx, my, cx, cy, cw2, rh)) {
                s.select_preset(i, true);
                return true;
            }
        }
    }

    // 3. Left Rail Middle: Switches (Left 54%) & Sequential Gear Tower (Right 46%)
    if (pt_in(mx, my, G.lx, G.ly_ctrl, G.lw, G.lh_ctrl)) {
        float sw_w = G.lw * 0.54f;
        if (mx < G.lx + sw_w) {
            float row_h = (G.lh_ctrl - 28.0f) * 0.25f;
            int r = std::clamp(static_cast<int>((my - (G.ly_ctrl + 22.0f)) / std::max(1.0f, row_h)), 0, 3);
            if (r == 0) s.ignition_on = !s.ignition_on;
            else if (r == 1) s.starter_on = !s.starter_on;
            else if (r == 2) { s.dyno_on = !s.dyno_on; s.dyno_sweeping = false; }
            else if (r == 3) { s.dyno_hold = !s.dyno_hold; if (s.dyno_hold) { s.dyno_on = true; s.dyno_target_rpm = std::max(1000.0, s.engine().telemetry().rpm); } }
            return true;
        } else {
            float mid_x = G.lx + sw_w + 0.5f * (G.lw - sw_w);
            if (mx < mid_x) s.gear = std::max(0, s.gear - 1);
            else s.gear = std::min(s.preset().num_gears, s.gear + 1);
            return true;
        }
    }

    // 4. Left Rail Bottom: Audio Mixer (Top 44%) + Sim Speed / Dyno RPM (Bottom 56%)
    if (pt_in(mx, my, G.lx, G.ly_mix, G.lw, G.lh_mix)) {
        float mix_split = G.ly_mix + G.lh_mix * 0.45f;
        if (my < mix_split) {
            int slot = std::clamp(static_cast<int>((mx - G.lx) / (G.lw / 6.0f)), 0, 5);
            DragTarget targets[6] = {
                DragTarget::DialVol, DragTarget::DialConv, DragTarget::DialHfBoost,
                DragTarget::DialLfCut, DragTarget::DialHfCut, DragTarget::DialLvl
            };
            float vals[6] = {
                s.audio_params.master_vol, s.audio_params.conv_resonance, s.audio_params.high_freq_boost,
                s.audio_params.low_freq_cut, s.audio_params.high_freq_cut, s.audio_params.output_level
            };
            drag_ = targets[slot];
            drag_start_y_ = my;
            drag_start_val_ = vals[slot];
            return true;
        } else {
            if (mx < G.lx + G.lw * 0.5f) {
                drag_ = DragTarget::DialSimSpeed;
                drag_start_y_ = my;
                drag_start_val_ = static_cast<float>(s.sim_speed_mult);
            } else {
                drag_ = DragTarget::DialDynoRpm;
                drag_start_y_ = my;
                drag_start_val_ = static_cast<float>(s.dyno_target_rpm);
                s.dyno_on = true;
                s.dyno_sweeping = false;
            }
            return true;
        }
    }

    // 5. Right Column Pedals: Vertical Throttle (Left) & Clutch (Right) + [-10%] [IDLE] [+10%]
    if (pt_in(mx, my, G.rx, G.ry_ped, G.rw, G.rh_ped)) {
        float by_t = G.ry_ped + G.rh_ped - 26.0f;
        if (my >= by_t - 2.0f) {
            float pad = 8.0f;
            float bw3 = (G.rw - 2.0f * pad - 8.0f) / 3.0f;
            float x0 = G.rx + pad;
            if (mx < x0 + bw3 + 2.0f) s.throttle = std::max(0.0, s.throttle - 0.10);
            else if (mx < x0 + 2.0f * (bw3 + 4.0f)) s.throttle = 0.0;
            else s.throttle = std::min(1.0, s.throttle + 0.10);
            s.dyno_sweeping = false;
            return true;
        }
        drag_ = (mx < G.rx + 0.5f * G.rw) ? DragTarget::ThrottleSlider : DragTarget::ClutchSlider;
        apply_drag(mx, my, win_w, win_h, s);
        return true;
    }

    return false;
}

bool CockpitUI::handle_mouse_move(float mx, float my, float win_w, float win_h, ManifoldSession& s) {
    hover_x_ = mx;
    hover_y_ = my;
    if (drag_ != DragTarget::None) {
        apply_drag(mx, my, win_w, win_h, s);
        return true;
    }
    return false;
}

void CockpitUI::handle_mouse_up(ManifoldSession& s) {
    (void)s;
    drag_ = DragTarget::None;
}

void CockpitUI::draw(
    Canvas2D& c, float win_w, float win_h, float fps,
    const ManifoldSession& s, const EngineAudioSynth& audio)
{
    CarbonGrid G(win_w, win_h);
    const auto& pr = s.preset();
    const auto& eng = s.engine();
    auto tel = eng.telemetry();
    const auto& cyls = eng.cylinders();
    char buf[96];

    float raw_mph = static_cast<float>(s.vehicle_speed_ms * 2.23694);
    float raw_lbft = static_cast<float>(tel.brake_torque_nm * 0.737562);
    float raw_hp = static_cast<float>(tel.brake_power_kw * 1.34102);
    float raw_inhg = static_cast<float>((tel.intake_manifold_pressure_pa - 101325.0) * 0.0002953);
    float raw_ve = static_cast<float>(tel.volumetric_efficiency * 100.0);
    float raw_lph = static_cast<float>((tel.fuel_flow_kg_s / 0.745) * 3600.0);

    if (!disp_init_ || last_preset_ != s.preset_index()) {
        last_preset_ = s.preset_index();
        disp_init_ = true;
        disp_fps_ = fps;
        disp_rtdt_ = static_cast<float>(s.rt_dt_pct);
        disp_rpm_ = static_cast<float>(tel.rpm);
        disp_mph_ = raw_mph;
        disp_torque_lbft_ = raw_lbft;
        disp_power_hp_ = raw_hp;
        disp_map_inhg_ = raw_inhg;
        disp_scfm_ = static_cast<float>(s.air_scfm);
        disp_ve_pct_ = raw_ve;
        disp_lph_ = raw_lph;
        disp_afr_ = static_cast<float>(s.inst_afr);
        disp_o2_ = static_cast<float>(s.ex_o2_norm);
    } else {
        auto smooth = [](float& d, float target, float a) { d += (target - d) * a; };
        smooth(disp_fps_, fps, 0.06f);
        smooth(disp_rtdt_, static_cast<float>(s.rt_dt_pct), 0.08f);
        smooth(disp_rpm_, static_cast<float>(tel.rpm), 0.42f);
        smooth(disp_mph_, raw_mph, 0.35f);
        smooth(disp_torque_lbft_, raw_lbft, 0.14f);
        smooth(disp_power_hp_, raw_hp, 0.14f);
        smooth(disp_map_inhg_, raw_inhg, 0.14f);
        smooth(disp_scfm_, static_cast<float>(s.air_scfm), 0.14f);
        smooth(disp_ve_pct_, raw_ve, 0.14f);
        smooth(disp_lph_, raw_lph, 0.12f);
        smooth(disp_afr_, static_cast<float>(s.inst_afr), 0.14f);
        smooth(disp_o2_, static_cast<float>(s.ex_o2_norm), 0.14f);
    }

    c.fill_rect(0.0f, 0.0f, win_w, win_h, kBg);

    // =========================================================================
    // 1. TOP HEADER BAR: Identity, Shift-Light LED Strip & Quick Actions
    // =========================================================================
    draw_card(c, G.hx, G.hy, G.hw, G.hh);
    // Compact Carbon M Badge
    c.fill_rect(G.hx + 7.0f, G.hy + 7.0f, 38.0f, 38.0f, kBay, 4.0f);
    c.stroke_rect(G.hx + 7.0f, G.hy + 7.0f, 38.0f, 38.0f, kBorder, 1.0f, 4.0f);
    {
        float mlx = G.hx + 14.0f, mrx = G.hx + 38.0f;
        float mty = G.hy + 15.0f, mby = G.hy + 37.0f;
        c.line(mlx, mby, mlx, mty, kTextHi, 3.8f);
        c.line(mlx, mty, 0.5f * (mlx + mrx), mty + 15.0f, kYellow, 3.4f);
        c.line(0.5f * (mlx + mrx), mty + 15.0f, mrx, mty, kYellow, 3.4f);
        c.line(mrx, mty, mrx, mby, kTextHi, 3.8f);
    }
    c.text(G.hx + 54.0f, G.hy + 8.0f, "MANIFOLD // PIT-WALL", 14.0f, kTextHi);
    double disp_l = eng.displacement_m3() * 1000.0;
    std::snprintf(buf, sizeof(buf), "%s  |  %.1fL  CR %.1f:1", pr.full_title.c_str(), disp_l, pr.spec.compression_ratio);
    c.text(G.hx + 54.0f, G.hy + 30.0f, buf, 9.5f, kYellow);

    // Center Shift-Light 16-LED RPM Bar
    {
        float led_tot_w = std::min(380.0f, G.hw * 0.28f);
        float lx0 = G.hx + G.hw * 0.5f - 0.5f * led_tot_w + 30.0f;
        float lw_seg = (led_tot_w - 15.0f * 4.0f) / 16.0f;
        float rpm_norm = std::clamp(disp_rpm_ / static_cast<float>(pr.spec.redline_rpm), 0.0f, 1.05f);
        for (int k = 0; k < 16; ++k) {
            float thresh = 0.28f + 0.70f * (static_cast<float>(k) / 15.0f);
            bool lit = (rpm_norm >= thresh);
            Color lc = (k < 6) ? kGreen : ((k < 11) ? kYellow : ((k < 14) ? kRed : kCyan));
            Color col = lit ? lc : Color{lc.r * 0.14f, lc.g * 0.14f, lc.b * 0.14f, 1.0f};
            c.fill_rect(lx0 + k * (lw_seg + 4.0f), G.hy + 10.0f, lw_seg, 11.0f, col, 2.0f);
        }
        const char* status_txt = !s.ignition_on ? (tel.rpm < 15.0 ? "ENGINE STOPPED" : "IGNITION OFF (FUEL CUT)") :
                                 (s.starter_on ? "STARTER CRANKING..." :
                                 (s.dfco_active ? "COASTDOWN FUEL CUT (DFCO)" :
                                 (tel.rpm > pr.spec.redline_rpm ? "REV LIMITER ACTIVE" :
                                 (s.dyno_sweeping ? "DYNO SWEEP PULL" : "SYSTEM NOMINAL"))));
        Color status_col = s.starter_on ? kOrange : (!s.ignition_on || tel.rpm > pr.spec.redline_rpm ? kRed : (s.dfco_active ? kCyan : kGreen));
        c.text_centered(lx0 + 0.5f * led_tot_w, G.hy + 30.0f, status_txt, 9.0f, status_col);
    }

    // Right Action Buttons & Telemetry Status Badges
    {
        float bw = 74.0f;
        float bx_end = G.hx + G.hw - 8.0f;
        float by = G.hy + 14.0f;
        draw_btn(c, bx_end - bw, by, bw, 24.0f, s.view_all_cylinders ? "VIEW: ALL" : "VIEW: END", s.view_all_cylinders, hover_x_, hover_y_, kCyan);
        draw_btn(c, bx_end - 2.0f * bw - 5.0f, by, bw, 24.0f, s.audio_params.muted ? "MUTED" : "AUDIO ON", !s.audio_params.muted, hover_x_, hover_y_, kCyan);
        draw_btn(c, bx_end - 3.0f * bw - 10.0f, by, bw, 24.0f, "DYNO PULL", s.dyno_sweeping, hover_x_, hover_y_, kYellow);
        draw_btn(c, bx_end - 4.0f * bw - 15.0f, by, bw, 24.0f, "RESET", false, hover_x_, hover_y_, kYellow);

        float stat_x = bx_end - 4.0f * bw - 26.0f;
        std::snprintf(buf, sizeof(buf), "FPS %.0f  |  RT %.0f%%  |  LAT %.0fMS", disp_fps_, disp_rtdt_, audio.latency_ms());
        if (stat_x > G.hx + G.hw * 0.5f + 225.0f) {
            c.text_right(stat_x, G.hy + 21.0f, buf, 8.5f, kTextDim);
        }
    }

    // =========================================================================
    // 2. LEFT RAIL: 13-Engine Selector, Switches & Gearbox, Audio Mixer & Sim
    // =========================================================================
    // 2a. Engines Grid
    draw_card(c, G.lx, G.ly_eng, G.lw, G.lh_eng, "ENGINES (13)");
    {
        const auto& all_p = get_engine_presets();
        float pad = 8.0f;
        float gx0 = G.lx + pad;
        float gy0 = G.ly_eng + 24.0f;
        float cw2 = (G.lw - 2.0f * pad - 5.0f) * 0.5f;
        float rh = (G.lh_eng - 30.0f - 6.0f * 4.0f) / 7.0f;
        for (int i = 0; i < static_cast<int>(all_p.size()); ++i) {
            int col = i % 2;
            int row = i / 2;
            float px = gx0 + col * (cw2 + 5.0f);
            float py = gy0 + row * (rh + 4.0f);
            bool act = (i == s.preset_index());
            draw_btn(c, px, py, cw2, rh, all_p[static_cast<std::size_t>(i)].short_name, act, hover_x_, hover_y_, kYellow);
        }
    }

    // 2b. Switches & Sequential Gearbox Tower
    draw_card(c, G.lx, G.ly_ctrl, G.lw, G.lh_ctrl, "SYSTEMS & GEARBOX");
    {
        float sw_w = G.lw * 0.54f;
        c.line(G.lx + sw_w, G.ly_ctrl + 22.0f, G.lx + sw_w, G.ly_ctrl + G.lh_ctrl - 6.0f, kBorder, 1.0f);
        const char* swnames[4] = {"IGNITION", "STARTER", "DYNO.", "HOLD RPM"};
        bool swstate[4] = {s.ignition_on, s.starter_on, s.dyno_on, s.dyno_hold};
        float row_h = (G.lh_ctrl - 28.0f) * 0.25f;
        for (int r = 0; r < 4; ++r) {
            float ry = G.ly_ctrl + 22.0f + r * row_h;
            c.text(G.lx + 10.0f, ry + 0.30f * row_h, swnames[r], 9.0f, swstate[r] ? kTextHi : kTextDim);
            Color led = swstate[r] ? ((r == 1) ? kYellow : (r == 0 ? kGreen : kCyan)) : kTrack;
            c.fill_rect(G.lx + sw_w - 38.0f, ry + 0.38f * row_h, 28.0f, 5.0f, led, 2.0f);
        }

        float gx = G.lx + sw_w + 0.5f * (G.lw - sw_w);
        std::string g_txt = (s.gear == 0) ? "N" : std::to_string(s.gear);
        c.text(G.lx + sw_w + 10.0f, G.ly_ctrl + 0.45f * G.lh_ctrl, "[-]", 9.0f, kTextDim);
        c.text_right(G.lx + G.lw - 10.0f, G.ly_ctrl + 0.45f * G.lh_ctrl, "[+]", 9.0f, kTextDim);
        c.text_centered(gx, G.ly_ctrl + 0.30f * G.lh_ctrl, g_txt, 38.0f, (s.gear == 0) ? kTextHi : kYellow);
        const char* seq_tag = pr.straight_cut_gears ? " SEQ" : "";
        if (s.gear == 0) std::snprintf(buf, sizeof(buf), "%dSP FD %.2f%s", pr.num_gears, pr.final_drive, seq_tag);
        else std::snprintf(buf, sizeof(buf), "%.2f | %.2f%s", pr.gear_ratios[static_cast<std::size_t>(s.gear)], pr.final_drive, seq_tag);
        c.text_centered(gx, G.ly_ctrl + G.lh_ctrl - 18.0f, buf, 8.5f, kTextDim);
    }

    // 2c. Audio Mixer Dials + Sim Speed & Dyno Target
    draw_card(c, G.lx, G.ly_mix, G.lw, G.lh_mix, "MIXER & DYNO BENCH");
    {
        float cw6 = G.lw / 6.0f;
        const char* mnames[6] = {"VOL", "CONV", "+HF", "-LF", "-HF", "LVL"};
        float mvals[6] = {
            s.audio_params.master_vol, s.audio_params.conv_resonance, s.audio_params.high_freq_boost,
            s.audio_params.low_freq_cut, s.audio_params.high_freq_cut / 0.96f, s.audio_params.output_level
        };
        float r_mix = std::min(cw6 * 0.35f, G.lh_mix * 0.135f);
        float cy_m = G.ly_mix + G.lh_mix * 0.29f;
        for (int i = 0; i < 6; ++i) {
            std::snprintf(buf, sizeof(buf), "%.0f", mvals[i] * 100.0f);
            draw_dial(c, G.lx + (i + 0.5f) * cw6, cy_m, r_mix, mnames[i], buf, mvals[i], kCyan);
        }

        float split_y = G.ly_mix + G.lh_mix * 0.46f;
        c.line(G.lx + 8.0f, split_y, G.lx + G.lw - 8.0f, split_y, kBorder, 1.0f);
        float r_big = std::min(G.lw * 0.145f, G.lh_mix * 0.185f);
        float cy_b = G.ly_mix + G.lh_mix * 0.75f;
        std::snprintf(buf, sizeof(buf), "%.2fx", s.sim_speed_mult);
        draw_dial(c, G.lx + 0.25f * G.lw, cy_b, r_big, "SIM SPEED", buf,
                  static_cast<float>((s.sim_speed_mult - 0.05) / 1.45), kCyan);
        std::snprintf(buf, sizeof(buf), "%.0f RPM", s.dyno_target_rpm);
        draw_dial(c, G.lx + 0.75f * G.lw, cy_b, r_big, "DYNO TARGET", buf,
                  static_cast<float>(s.dyno_target_rpm / pr.spec.redline_rpm), kYellow);
    }

    // =========================================================================
    // 3. CENTER HERO BAY: 60% Engine Cutaway + Firing Tiles + Exhaust Flow
    // =========================================================================
    draw_card(c, G.cx, G.cy_bay, G.cw, G.ch_bay, nullptr, kBay);
    eng_vis_.draw(c, G.cx, G.cy_bay, G.cw, G.ch_bay, s);
    // Integrated Hero HUD Overlay Readouts
    {
        c.text(G.cx + 12.0f, G.cy_bay + 10.0f, pr.config_label, 10.0f, kTextDim);
        std::snprintf(buf, sizeof(buf), "%.0f RPM", disp_rpm_);
        c.text(G.cx + 12.0f, G.cy_bay + 24.0f, buf, 20.0f, (disp_rpm_ > pr.spec.redline_rpm * 0.90f) ? kRed : kTextHi);
        std::snprintf(buf, sizeof(buf), "%.0f MPH", disp_mph_);
        c.text(G.cx + 12.0f, G.cy_bay + 48.0f, buf, 11.0f, kCyan);

        std::snprintf(buf, sizeof(buf), "%.0f HP", disp_power_hp_);
        c.text_right(G.cx + G.cw - 12.0f, G.cy_bay + 10.0f, buf, 18.0f, kYellow);
        std::snprintf(buf, sizeof(buf), "%.0f LB-FT", disp_torque_lbft_);
        c.text_right(G.cx + G.cw - 12.0f, G.cy_bay + 33.0f, buf, 12.0f, kTextHi);
        std::snprintf(buf, sizeof(buf), "BUF %.0f%%  |  %d HZ", audio.buffer_fill_pct(), audio.sample_rate());
        c.text(G.cx + 12.0f, G.cy_bay + G.ch_bay - 20.0f, buf, 9.0f, kTextDim);
    }

    // Center Strip: Cylinder Firing Bar + Total Exhaust Flow
    draw_card(c, G.cx, G.cy_strip, G.cw, G.ch_strip);
    {
        int n_cyl = std::max(1, static_cast<int>(cyls.size()));
        float pad = 8.0f;
        float tile_w = (G.cw - 2.0f * pad - (n_cyl - 1) * 4.0f) / static_cast<float>(n_cyl);
        for (int i = 0; i < n_cyl; ++i) {
            float tx = G.cx + pad + i * (tile_w + 4.0f);
            float ty = G.cy_strip + 6.0f;
            float glow = s.cyl_fire_glow()[static_cast<std::size_t>(i)];
            Color fill{0.08f + 0.88f * glow, 0.10f + 0.65f * glow, 0.14f, 1.0f};
            c.fill_rect(tx, ty, tile_w, 22.0f, fill, 2.0f);
            c.stroke_rect(tx, ty, tile_w, 22.0f, glow > 0.35f ? kYellow : kBorder, 1.0f, 2.0f);
            std::snprintf(buf, sizeof(buf), "C%d", i + 1);
            c.text_centered(tx + 0.5f * tile_w, ty + 6.0f, buf, 8.5f, glow > 0.45f ? kBg : kTextDim);
        }

        const auto& eh = s.exhaust_flow_hist();
        if (eh.size() >= 2) {
            float ex0 = G.cx + 8.0f, ey0 = G.cy_strip + 34.0f;
            float ew = G.cw - 16.0f, ehh = G.ch_strip - 40.0f;
            c.text(ex0, ey0, "TOTAL EXHAUST HEADER FLOW", 8.5f, kTextDim);
            c.push_clip(ex0, ey0 + 10.0f, ew, ehh - 10.0f);
            float ym = ey0 + 10.0f + 0.55f * (ehh - 10.0f);
            float scale_y = (ehh - 14.0f) * 0.45f;
            c.line(ex0, ym, ex0 + ew, ym, kTrack, 1.0f);
            float mx_e = 1.2f;
            for (float v : eh) mx_e = std::max(mx_e, std::abs(v));
            std::vector<Float2> pts(eh.size());
            for (std::size_t i = 0; i < eh.size(); ++i) {
                float tx = static_cast<float>(i) / static_cast<float>(eh.size() - 1);
                pts[i] = {ex0 + tx * ew, ym - (eh[i] / mx_e - 0.35f) * scale_y};
            }
            c.polyline(pts.data(), static_cast<int>(pts.size()), kYellow, 1.8f);
            c.pop_clip();
        }
    }

    // =========================================================================
    // 4. RIGHT COLUMN: Twin Gauges, Throttle/Clutch Pedals, Telemetry Bars
    // =========================================================================
    // 4a. Twin Gauges (Tachometer & Speedometer)
    draw_card(c, G.rx, G.ry_dial, G.rw, G.rh_dial);
    {
        float r_g = std::min(G.rw * 0.195f, G.rh_dial * 0.33f);
        float cy_g = G.ry_dial + G.rh_dial * 0.55f;
        std::snprintf(buf, sizeof(buf), "%.0f RPM", disp_rpm_);
        draw_dial(c, G.rx + 0.26f * G.rw, cy_g, r_g, "TACHOMETER", buf,
                  std::clamp(disp_rpm_ / static_cast<float>(pr.spec.redline_rpm), 0.0f, 1.0f), kYellow, 0.82f);
        std::snprintf(buf, sizeof(buf), "%.0f MPH", disp_mph_);
        draw_dial(c, G.rx + 0.74f * G.rw, cy_g, r_g, "SPEED", buf,
                  std::clamp(disp_mph_ / static_cast<float>(pr.speed_dial_max_mph), 0.0f, 1.0f), kCyan);
    }

    // 4b. Throttle (Q/W) & Clutch Pedals
    draw_card(c, G.rx, G.ry_ped, G.rw, G.rh_ped, "PEDALS (THROTTLE Q/W | CLUTCH)");
    {
        float top = G.ry_ped + 26.0f;
        float bot = G.ry_ped + G.rh_ped - 46.0f;
        float bar_h = std::max(20.0f, bot - top);

        auto draw_pedal = [&](float px_c, float val, Color col, const char* lbl) {
            c.fill_rect(px_c - 18.0f, top, 36.0f, bar_h, kTrack, 3.0f);
            c.stroke_rect(px_c - 18.0f, top, 36.0f, bar_h, kBorder, 1.0f, 3.0f);
            float fh = std::clamp(val, 0.0f, 1.0f) * bar_h;
            if (fh > 1.0f) {
                c.fill_rect(px_c - 16.0f, bot - fh, 32.0f, fh, col, 2.0f);
            }
            for (int t = 1; t < 5; ++t) {
                float ty = bot - (static_cast<float>(t) / 5.0f) * bar_h;
                c.line(px_c - 22.0f, ty, px_c - 18.0f, ty, kTextDim, 1.0f);
            }
            std::snprintf(buf, sizeof(buf), "%s %.0f%%", lbl, val * 100.0f);
            c.text_centered(px_c, G.ry_ped + G.rh_ped - 41.0f, buf, 9.0f, kTextHi);
        };

        draw_pedal(G.rx + 0.28f * G.rw, static_cast<float>(s.throttle), kYellow, "THR");
        draw_pedal(G.rx + 0.72f * G.rw, static_cast<float>(s.clutch), kCyan, "CLT");

        float pad = 8.0f;
        float bw3 = (G.rw - 2.0f * pad - 8.0f) / 3.0f;
        float by_t = G.ry_ped + G.rh_ped - 25.0f;
        draw_btn(c, G.rx + pad, by_t, bw3, 18.0f, "-10%", false, hover_x_, hover_y_, kYellow);
        draw_btn(c, G.rx + pad + bw3 + 4.0f, by_t, bw3, 18.0f, "IDLE", s.throttle < 0.01, hover_x_, hover_y_, kYellow);
        draw_btn(c, G.rx + pad + 2.0f * (bw3 + 4.0f), by_t, bw3, 18.0f, "+10%", false, hover_x_, hover_y_, kYellow);
    }

    // 4c. Boost, Volumetric Efficiency, Airflow, AFR & Fuel Bars
    draw_card(c, G.rx, G.ry_met, G.rw, G.rh_met, "ENGINE TELEMETRY");
    {
        float mx = G.rx + 10.0f;
        float mw = G.rw - 20.0f;
        float step_y = (G.rh_met - 30.0f) / 5.0f;
        float y0 = G.ry_met + 25.0f;

        float map_pa_disp = 101325.0f + disp_map_inhg_ / 0.0002953f;
        float map_span = std::max(110000.0f, static_cast<float>(pr.spec.ambient_pressure_pa) - 10000.0f);
        std::snprintf(buf, sizeof(buf), "%.1f INHG", disp_map_inhg_);
        draw_bar_meter(c, mx, y0, mw, "MANIFOLD PRESS.", buf, (map_pa_disp - 25000.0f) / map_span, kCyan);

        std::snprintf(buf, sizeof(buf), "%.1f%%", disp_ve_pct_);
        draw_bar_meter(c, mx, y0 + step_y, mw, "VOLUMETRIC EFF.", buf, disp_ve_pct_ / 120.0f, kGreen);

        std::snprintf(buf, sizeof(buf), "%.1f SCFM", disp_scfm_);
        draw_bar_meter(c, mx, y0 + 2.0f * step_y, mw, "AIRFLOW", buf, disp_scfm_ / 950.0f, kCyan);

        std::snprintf(buf, sizeof(buf), "%.1f  |  O2 %.2f", disp_afr_, disp_o2_);
        draw_bar_meter(c, mx, y0 + 3.0f * step_y, mw, "IN. AFR / EX. O2", buf, (disp_afr_ - 10.0f) / 10.0f, kYellow);

        std::snprintf(buf, sizeof(buf), "%.3f L  |  %.1f L/HR", s.fuel_consumed_l, disp_lph_);
        draw_bar_meter(c, mx, y0 + 4.0f * step_y, mw, "FUEL CONSUMED", buf, disp_lph_ / 180.0f, kOrange);
    }

    // =========================================================================
    // 5. BOTTOM FULL-WIDTH TELEMETRY DOCK (4 Wide High-Res Panels)
    // =========================================================================
    float pw4 = (G.bw - 3.0f * G.g) * 0.25f;
    auto dock_box = [&](int idx, const char* title) -> std::array<float, 4> {
        float px = G.bx + idx * (pw4 + G.g);
        draw_card(c, px, G.by, pw4, G.bh, title);
        return {px + 8.0f, G.by + 24.0f, pw4 - 16.0f, G.bh - 32.0f};
    };

    // Panel 0: Audio Waveform
    {
        auto b = dock_box(0, "AUDIO WAVEFORM (44.1 KHZ)");
        const auto& aw = audio.recent_waveform();
        if (aw.size() >= 2) {
            c.push_clip(b[0], b[1], b[2], b[3]);
            float ym = b[1] + 0.5f * b[3];
            c.line(b[0], ym, b[0] + b[2], ym, kTrack, 1.0f);
            std::vector<Float2> pts(aw.size());
            for (std::size_t i = 0; i < aw.size(); ++i) {
                pts[i] = {b[0] + (static_cast<float>(i) / (aw.size() - 1)) * b[2], ym - aw[i] * b[3] * 0.45f};
            }
            c.polyline(pts.data(), static_cast<int>(pts.size()), kCyan, 1.6f);
            c.pop_clip();
        }
    }

    // Panel 1: Dyno Torque & Power Sweep Curve
    {
        auto b = dock_box(1, "DYNO TORQUE (YLW) & POWER (CYN)");
        c.push_clip(b[0], b[1], b[2], b[3]);
        const auto& db = s.dyno_curve();
        float max_t = 220.0f, max_p = 200.0f;
        for (const auto& bn : db) {
            if (bn.recorded) {
                max_t = std::max(max_t, bn.torque_nm * 0.73756f);
                max_p = std::max(max_p, bn.power_kw * 1.34102f);
            }
        }
        std::vector<Float2> t_pts, p_pts;
        float max_rpm = static_cast<float>(pr.spec.redline_rpm + 300.0);
        for (const auto& bn : db) {
            if (!bn.recorded) continue;
            float rx = b[0] + std::clamp(bn.rpm / max_rpm, 0.0f, 1.0f) * b[2];
            t_pts.push_back({rx, b[1] + b[3] - ((bn.torque_nm * 0.73756f) / max_t) * b[3] * 0.88f});
            p_pts.push_back({rx, b[1] + b[3] - ((bn.power_kw * 1.34102f) / max_p) * b[3] * 0.88f});
        }
        if (t_pts.size() >= 2) c.polyline(t_pts.data(), static_cast<int>(t_pts.size()), kYellow, 1.8f);
        if (p_pts.size() >= 2) c.polyline(p_pts.data(), static_cast<int>(p_pts.size()), kCyan, 1.8f);
        c.pop_clip();
    }

    // Panel 2: Cylinder 1 P-V Indicator Diagram
    {
        auto b = dock_box(2, "CYL 1 P-V INDICATOR LOOP");
        const auto& pv = s.pv_loop();
        if (pv.size() >= 3) {
            c.push_clip(b[0], b[1], b[2], b[3]);
            float mn_v = 1e9f, mx_v = -1e9f, mx_p = 12.0f;
            for (const auto& pt : pv) {
                mn_v = std::min(mn_v, pt.vol_cm3);
                mx_v = std::max(mx_v, pt.vol_cm3);
                mx_p = std::max(mx_p, pt.pressure_bar);
            }
            std::vector<Float2> pts(pv.size());
            for (std::size_t i = 0; i < pv.size(); ++i) {
                float tx = (pv[i].vol_cm3 - mn_v) / std::max(1.0f, mx_v - mn_v);
                float ty = std::clamp(pv[i].pressure_bar / mx_p, 0.0f, 1.0f);
                pts[i] = {b[0] + tx * b[2], b[1] + b[3] - ty * b[3] * 0.90f};
            }
            c.polyline(pts.data(), static_cast<int>(pts.size()), kYellow, 1.6f, true);
            c.pop_clip();
        }
    }

    // Panel 3: 720-deg Valve Lift, Cylinder Pressure & Temperature
    {
        auto b = dock_box(3, "720 DEG VALVES, PRESSURE & TEMP");
        c.push_clip(b[0], b[1], b[2], b[3]);
        const int N = 90;
        std::vector<Float2> in_pts(N), ex_pts(N);
        auto cam_lift = [](double deg, double o, double cl) -> float {
            double dur = cl - o;
            if (dur <= 0.0) return 0.0f;
            double d = std::fmod(deg - o, 720.0);
            if (d < 0.0) d += 720.0;
            if (d >= dur) return 0.0f;
            double sv = std::sin(3.14159265 * d / dur);
            return static_cast<float>(sv * sv);
        };
        for (int i = 0; i < N; ++i) {
            float tx = static_cast<float>(i) / (N - 1);
            double deg = tx * 720.0;
            float lx = b[0] + tx * b[2];
            in_pts[static_cast<std::size_t>(i)] = {lx, b[1] + b[3] - cam_lift(deg, pr.spec.intake_open_deg, pr.spec.intake_close_deg) * b[3] * 0.45f};
            ex_pts[static_cast<std::size_t>(i)] = {lx, b[1] + b[3] - cam_lift(deg, pr.spec.exhaust_open_deg, pr.spec.exhaust_close_deg) * b[3] * 0.45f};
        }
        c.polyline(in_pts.data(), N, kCyan, 1.3f);
        c.polyline(ex_pts.data(), N, kOrange, 1.3f);

        const auto& p7 = s.cyl_pressure_720();
        const auto& t7 = s.cyl_temp_720();
        if (p7.size() >= 2) {
            float mx_p = 15.0f, mx_t = 1200.0f;
            for (float v : p7) mx_p = std::max(mx_p, v);
            for (float v : t7) mx_t = std::max(mx_t, v);
            std::vector<Float2> pp(p7.size()), tp(t7.size());
            for (std::size_t i = 0; i < p7.size(); ++i) {
                float tx = static_cast<float>(i) / static_cast<float>(p7.size() - 1);
                pp[i] = {b[0] + tx * b[2], b[1] + b[3] - (p7[i] / mx_p) * b[3] * 0.88f};
                tp[i] = {b[0] + tx * b[2], b[1] + b[3] - (t7[i] / mx_t) * b[3] * 0.88f};
            }
            c.polyline(pp.data(), static_cast<int>(pp.size()), kYellow, 1.6f);
            c.polyline(tp.data(), static_cast<int>(tp.size()), {0.95f, 0.35f, 0.25f, 0.85f}, 1.3f);
        }

        if (!cyls.empty()) {
            float cur_x = b[0] + (static_cast<float>(cyls[0].cycle_angle_deg) / 720.0f) * b[2];
            c.line(cur_x, b[1], cur_x, b[1] + b[3], {0.95f, 0.96f, 0.97f, 0.65f}, 1.2f);
        }
        c.pop_clip();
    }
}

} // namespace mf
