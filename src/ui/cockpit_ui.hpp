#pragma once

#include "render/canvas_2d.hpp"
#include "render/engine_renderer.hpp"
#include "sim/manifold_session.hpp"

namespace mf {

class CockpitUI {
public:
    bool handle_mouse_down(float mx, float my, int button, float win_w, float win_h, ManifoldSession& s);
    bool handle_mouse_move(float mx, float my, float win_w, float win_h, ManifoldSession& s);
    void handle_mouse_up(ManifoldSession& s);

    void draw(Canvas2D& c, float win_w, float win_h, float fps, const ManifoldSession& s, const EngineAudioSynth& audio);

private:
    enum class DragTarget {
        None,
        DialVol, DialConv, DialHfBoost, DialLfCut, DialHfCut, DialLvl,
        DialSimSpeed, DialDynoRpm, ThrottleSlider, ClutchSlider
    };

    void apply_drag(float mx, float my, float win_w, float win_h, ManifoldSession& s);
    static void draw_dial(
        Canvas2D& c, float cx, float cy, float r, const char* title, const std::string& val_str,
        float norm_v, Color arc_col = {0.220f, 0.741f, 0.973f, 1.0f}, float red_start = 1.01f);

    DragTarget drag_ = DragTarget::None;
    float drag_start_y_ = 0.0f;
    float drag_start_val_ = 0.0f;
    float hover_x_ = -1.0f, hover_y_ = -1.0f;
    EngineRenderer eng_vis_;

    // Gauge display smoothing (eliminates frame-to-frame needle & digital jitter)
    int last_preset_ = -1;
    bool disp_init_ = false;
    float disp_fps_ = 60.0f;
    float disp_rtdt_ = 100.0f;
    float disp_rpm_ = 900.0f;
    float disp_mph_ = 0.0f;
    float disp_torque_lbft_ = 0.0f;
    float disp_power_hp_ = 0.0f;
    float disp_map_inhg_ = 0.0f;
    float disp_scfm_ = 0.0f;
    float disp_ve_pct_ = 0.0f;
    float disp_lph_ = 0.0f;
    float disp_afr_ = 14.7f;
    float disp_o2_ = 0.02f;
};

} // namespace mf
