#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <cstdint>
#include <vector>

namespace mf {

struct AudioMixerParams {
    float master_vol = 0.72f;     // VOL (0..1)
    float conv_resonance = 0.68f; // CONV / exhaust header waveguide resonance (0..1)
    float high_freq_boost = 0.48f;// +HF / pipe bark & mechanical edge (0..1)
    float low_freq_cut = 0.12f;   // -LF (0..1)
    float high_freq_cut = 0.24f;  // -HF muffler smoothing (0..1)
    float output_level = 0.80f;   // LVL (0..1)
    bool muted = false;
};

struct AudioFrameTelemetry {
    int num_cylinders = 4;
    int preset_index = 0;
    std::array<float, 12> crank_phase_deg{};
    std::array<float, 12> bank_angle_deg{};
    std::array<float, 12> cyl_blowdown_bar{}; // Real pressure at EVO from NoGravity
    std::array<float, 12> cyl_peak_bar{};     // Real peak combustion pressure from NoGravity
    float rpm = 0.0f;
    float sim_speed_mult = 1.0f;
    float throttle = 0.0f;
    float map_bar = 0.35f;
    float exhaust_open_deg = 495.0f;
    float exhaust_close_deg = 730.0f;
    float intake_open_deg = -10.0f;
    float displacement_l = 2.0f;
    float redline_rpm = 7800.0f;
    bool ignition_on = true;
    bool fuel_cut = false;
    bool starter_active = false;
    bool straight_cut_gears = false;
    float gear_whine_gain = 0.0f;
    bool turbo_hybrid = false;
    int active_gear = 0;
    float clutch_engaged = 0.0f;
    float drive_load_norm = 0.0f;
};

class EngineAudioSynth {
public:
    ~EngineAudioSynth();

    bool init(int sample_rate = 44100);
    void shutdown();

    void synthesize_frame(const AudioFrameTelemetry& tel, float frame_dt, const AudioMixerParams& params);

    float latency_ms() const { return latency_ms_; }
    float buffer_fill_pct() const { return buffer_fill_pct_; }
    int sample_rate() const { return sample_rate_; }
    const std::vector<float>& recent_waveform() const { return vis_wave_; }
    const std::vector<float>& last_pcm() const { return pcm_scratch_; }

private:
    void configure_preset_waveguides(int preset_index, int n_cyl);

    SDL_AudioStream* stream_ = nullptr;
    int sample_rate_ = 44100;
    float latency_ms_ = 0.0f;
    float buffer_fill_pct_ = 0.0f;
    int configured_preset_ = -1;
    int configured_cyls_ = 0;

    double crank_deg_audio_ = 0.0;
    double rpm_smooth_ = 0.0;
    float fuel_env_ = 1.0f;
    float thr_smooth_ = 0.0f;
    float map_smooth_ = 0.35f;

    // 12 independent primary header runner waveguides -> L/R bank collectors -> midpipe -> tailpipe
    std::array<std::vector<float>, 12> prim_delay_{};
    std::array<std::size_t, 12> prim_idx_{};
    std::array<float, 12> prim_lp_{};
    std::vector<float> coll_l_delay_, coll_r_delay_, midpipe_delay_, tailpipe_delay_;
    std::size_t idx_cl_ = 0, idx_cr_ = 0, idx_mp_ = 0, idx_tp_ = 0;
    float mid_lp_ = 0.0f, tail_lp_ = 0.0f, tail_prev_ = 0.0f;

    // Cycle-to-cycle organic combustion & phase dispersion per cylinder (updated 1x per 720-deg stroke)
    std::array<double, 12> prev_c_ang_{};
    std::array<float, 12> cyl_cycle_gain_{};
    std::array<float, 12> cyl_cycle_phase_{};
    std::array<float, 12> cyl_static_trim_{};
    std::array<float, 12> blow_smooth_{};

    // Modal acoustic resonators: Helmholtz airbox (1 & 2), Exhaust muffler body, Block mechanical (1 & 2), Cam tick
    float air1_x_ = 0.0f, air1_v_ = 0.0f;
    float air2_x_ = 0.0f, air2_v_ = 0.0f;
    float body_x_ = 0.0f, body_v_ = 0.0f;
    float bark_x_ = 0.0f, bark_v_ = 0.0f;
    float blk1_x_ = 0.0f, blk1_v_ = 0.0f;
    float blk2_x_ = 0.0f, blk2_v_ = 0.0f;
    float cam_x_ = 0.0f, cam_v_ = 0.0f;

    float lp_state_ = 0.0f;
    float hp_state_ = 0.0f;
    float prev_x_ = 0.0f;
    float nl_dc_ = 0.0f;
    float starter_phase_ = 0.0f;
    float gear_phase_ = 0.0f;
    float turbo_spool_ = 0.0f;
    float turbo_phase_ = 0.0f;
    float bov_env_ = 0.0f;
    float bov_lfo_ = 0.0f;
    float prev_thr_bov_ = 0.0f;
    std::uint32_t rng_ = 0x9E3779B9u;

    std::vector<float> pcm_scratch_;
    std::vector<float> vis_wave_;
};

} // namespace mf
