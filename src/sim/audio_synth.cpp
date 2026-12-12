#include "sim/audio_synth.hpp"
#include <algorithm>
#include <cmath>

namespace mf {

namespace {

inline float tune_w(float freq_hz, int sample_rate) {
    return std::min(0.45f, (2.0f * 3.14159265f * freq_hz) / static_cast<float>(sample_rate));
}

inline float tune_d(float w, float zeta) {
    return std::clamp(2.0f * zeta * w, 0.002f, 0.70f);
}

inline float step_modal(float drive, float w, float d, float& x, float& v) {
    v += w * (drive - x) - d * v;
    x += w * v;
    return x;
}

} // namespace

EngineAudioSynth::~EngineAudioSynth() { shutdown(); }

bool EngineAudioSynth::init(int sample_rate) {
    sample_rate_ = std::max(22050, sample_rate);
    vis_wave_.assign(160, 0.0f);
    configure_preset_waveguides(0, 4);

    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = sample_rate_;
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!stream_) return false;
    SDL_ResumeAudioStreamDevice(stream_);
    return true;
}

void EngineAudioSynth::shutdown() {
    if (stream_) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
}

void EngineAudioSynth::configure_preset_waveguides(int preset_index, int n_cyl) {
    configured_preset_ = preset_index;
    configured_cyls_ = n_cyl;

    // Physical exhaust primary lengths (meters) per architecture; c_exh ~ 530 m/s
    // Unbalanced primary lengths preserve crank sub-harmonics & metallic header comb resonance
    std::array<float, 12> prim_m{};
    float coll_l_m = 0.44f, coll_r_m = 0.36f;
    float mid_m = 0.96f, tail_m = 0.72f;

    switch (preset_index) {
        case 0: // 2.0L DOHC I4: asymmetrical 4-2-1 unequal primaries
            prim_m = {0.62f, 0.41f, 0.48f, 0.71f};
            coll_l_m = 0.46f; coll_r_m = 0.35f;
            mid_m = 0.98f; tail_m = 0.68f;
            break;
        case 1: // 2.5L Boxer-4: Unequal-Length (UEL) twin-scroll headers for signature Boxer throb
            prim_m = {0.92f, 0.36f, 1.04f, 0.43f};
            coll_l_m = 0.48f; coll_r_m = 0.31f;
            mid_m = 0.92f; tail_m = 0.64f;
            break;
        case 2: // 3.0L 60-deg V6: asymmetrical dual 3-into-1 primaries
            prim_m = {0.64f, 0.47f, 0.55f, 0.42f, 0.72f, 0.58f};
            coll_l_m = 0.48f; coll_r_m = 0.38f;
            mid_m = 0.95f; tail_m = 0.66f;
            break;
        case 3: // 5.2L Crossplane V8: Staggered muscle headers + H-pipe balance
            prim_m = {0.56f, 0.49f, 0.67f, 0.59f, 0.78f, 0.71f, 0.63f, 0.53f};
            coll_l_m = 0.64f; coll_r_m = 0.55f;
            mid_m = 1.12f; tail_m = 0.78f;
            break;
        case 4: // 3.0L F1 V10: Tuned asymmetric 5-into-1 titanium headers for rich 2.5x + 5x F1 brass howl
            prim_m = {0.42f, 0.39f, 0.45f, 0.41f, 0.43f, 0.41f, 0.46f, 0.40f, 0.44f, 0.42f};
            coll_l_m = 0.49f; coll_r_m = 0.41f;
            mid_m = 0.88f; tail_m = 0.62f;
            break;
        case 5: // 6.2L Exotic V12: Matched 6-into-1 headers
            prim_m = {0.46f, 0.44f, 0.50f, 0.48f, 0.49f, 0.47f, 0.52f, 0.50f, 0.48f, 0.45f, 0.51f, 0.49f};
            coll_l_m = 0.42f; coll_r_m = 0.39f;
            mid_m = 0.94f; tail_m = 0.70f;
            break;
        case 6: // Lexus LFA 4.8L 1LR-GUE V10: Equal-length 5-into-1 headers & Yamaha resonant surge chamber
            prim_m = {0.48f, 0.47f, 0.49f, 0.48f, 0.50f, 0.48f, 0.49f, 0.47f, 0.50f, 0.48f};
            coll_l_m = 0.56f; coll_r_m = 0.52f;
            mid_m = 1.04f; tail_m = 0.76f;
            break;
        case 7: // Porsche 911 GT3 RS 4.0L Flat-6: Equal-length motorsport titanium 3-into-1 boxer headers
        case 8: // Porsche 911 GT3 RS Straight-Cut Race Sequential
            prim_m = {0.49f, 0.46f, 0.52f, 0.47f, 0.51f, 0.48f};
            coll_l_m = 0.43f; coll_r_m = 0.41f;
            mid_m = 0.86f; tail_m = 0.60f;
            break;
        case 9: // Honda RA620H 1.6L V6 Turbo Hybrid: Compact turbine-fed 3-into-1 manifolds -> single center exit
            prim_m = {0.36f, 0.35f, 0.39f, 0.37f, 0.41f, 0.38f};
            coll_l_m = 0.34f; coll_r_m = 0.32f;
            mid_m = 0.68f; tail_m = 0.52f;
            break;
        case 10: // Ferrari 12Cilindri 6.5L F140HD V12: Matched 6-into-1 Maranello headers
            prim_m = {0.47f, 0.45f, 0.50f, 0.48f, 0.49f, 0.47f, 0.52f, 0.50f, 0.48f, 0.46f, 0.51f, 0.49f};
            coll_l_m = 0.44f; coll_r_m = 0.41f;
            mid_m = 0.90f; tail_m = 0.66f;
            break;
        case 11: // Cadillac V-Series.R 5.5L LMC55R Hypercar V8: Deep staggered endurance side-headers
            prim_m = {0.54f, 0.48f, 0.64f, 0.56f, 0.72f, 0.66f, 0.60f, 0.52f};
            coll_l_m = 0.60f; coll_r_m = 0.53f;
            mid_m = 1.02f; tail_m = 0.72f;
            break;
        default: // 12: Ford Coyote 5.4L Hypercar V8: Throaty DOHC crossplane headers
            prim_m = {0.52f, 0.47f, 0.62f, 0.56f, 0.70f, 0.65f, 0.58f, 0.50f};
            coll_l_m = 0.58f; coll_r_m = 0.52f;
            mid_m = 1.08f; tail_m = 0.76f;
            break;
    }

    constexpr float kCExh = 530.0f;
    for (int i = 0; i < 12; ++i) {
        float len = (i < n_cyl) ? prim_m[static_cast<std::size_t>(i)] : 0.48f;
        int n_samp = std::clamp(static_cast<int>(std::round(len * sample_rate_ / kCExh)), 8, 256);
        prim_delay_[static_cast<std::size_t>(i)].assign(static_cast<std::size_t>(n_samp), 0.0f);
        prim_idx_[static_cast<std::size_t>(i)] = 0;
        prim_lp_[static_cast<std::size_t>(i)] = 0.0f;
        prev_c_ang_[static_cast<std::size_t>(i)] = 0.0;
        // Static cylinder-to-cylinder variation breaks uniform tone into rich multi-cylinder texture
        cyl_static_trim_[static_cast<std::size_t>(i)] = 0.90f + 0.032f * static_cast<float>((i * 5 + preset_index) % 7);
        cyl_cycle_gain_[static_cast<std::size_t>(i)] = cyl_static_trim_[static_cast<std::size_t>(i)];
        cyl_cycle_phase_[static_cast<std::size_t>(i)] = 0.0f;
        blow_smooth_[static_cast<std::size_t>(i)] = 1.0f;
    }

    coll_l_delay_.assign(static_cast<std::size_t>(std::clamp(static_cast<int>(std::round(coll_l_m * sample_rate_ / kCExh)), 8, 256)), 0.0f);
    coll_r_delay_.assign(static_cast<std::size_t>(std::clamp(static_cast<int>(std::round(coll_r_m * sample_rate_ / kCExh)), 8, 256)), 0.0f);
    midpipe_delay_.assign(static_cast<std::size_t>(std::clamp(static_cast<int>(std::round(mid_m * sample_rate_ / kCExh)), 12, 384)), 0.0f);
    tailpipe_delay_.assign(static_cast<std::size_t>(std::clamp(static_cast<int>(std::round(tail_m * sample_rate_ / kCExh)), 10, 320)), 0.0f);
    idx_cl_ = idx_cr_ = idx_mp_ = idx_tp_ = 0;
    mid_lp_ = tail_lp_ = tail_prev_ = 0.0f;

    air1_x_ = air1_v_ = air2_x_ = air2_v_ = 0.0f;
    body_x_ = body_v_ = bark_x_ = bark_v_ = 0.0f;
    blk1_x_ = blk1_v_ = blk2_x_ = blk2_v_ = 0.0f;
    cam_x_ = cam_v_ = 0.0f;

    lp_state_ = hp_state_ = prev_x_ = nl_dc_ = 0.0f;
    rpm_smooth_ = 0.0;
    thr_smooth_ = 0.0f;
    map_smooth_ = 0.35f;
    fuel_env_ = 1.0f;
    gear_phase_ = turbo_spool_ = turbo_phase_ = bov_env_ = bov_lfo_ = prev_thr_bov_ = 0.0f;
}

void EngineAudioSynth::synthesize_frame(
    const AudioFrameTelemetry& tel, float frame_dt, const AudioMixerParams& params)
{
    if (vis_wave_.size() != 160) vis_wave_.assign(160, 0.0f);

    const int n_cyl = std::clamp(tel.num_cylinders, 1, 12);
    if (configured_preset_ != tel.preset_index || configured_cyls_ != n_cyl || coll_l_delay_.empty()) {
        configure_preset_waveguides(tel.preset_index, n_cyl);
    }

    int total_samples = std::clamp(static_cast<int>(std::round(frame_dt * sample_rate_)), 128, 2048);
    if (stream_) {
        int queued_bytes = SDL_GetAudioStreamQueued(stream_);
        int queued_samples = queued_bytes / static_cast<int>(sizeof(float));
        float raw_lat = (1000.0f * queued_samples) / static_cast<float>(sample_rate_);
        latency_ms_ = (latency_ms_ < 0.01f) ? raw_lat : (0.94f * latency_ms_ + 0.06f * raw_lat);
        buffer_fill_pct_ = std::clamp((latency_ms_ / 60.0f) * 100.0f, 0.0f, 100.0f);
        if (queued_samples > static_cast<int>(0.055f * sample_rate_)) {
            total_samples = std::max(64, total_samples / 2);
        }
    }

    pcm_scratch_.assign(static_cast<std::size_t>(total_samples), 0.0f);

    if (tel.rpm < 15.0f && !tel.starter_active) {
        if (std::abs(lp_state_) < 1e-4f && std::abs(hp_state_) < 1e-4f) {
            rpm_smooth_ = 0.0;
            if (stream_) SDL_PutAudioStreamData(stream_, pcm_scratch_.data(), total_samples * static_cast<int>(sizeof(float)));
            std::fill(vis_wave_.begin(), vis_wave_.end(), 0.0f);
            return;
        }
    }

    const float gain = params.muted ? 0.0f : (params.master_vol * params.output_level);
    const float conv_amt = std::clamp(params.conv_resonance, 0.0f, 0.95f);
    // Open exhaust bandwidth up to ~6-10 kHz so crisp harmonics pass naturally without dullness
    const float lp_alpha = std::clamp(0.18f + 0.72f * (1.0f - std::clamp(params.high_freq_cut, 0.0f, 0.96f)), 0.05f, 0.90f);
    const float hp_alpha = 0.992f + 0.006f * std::clamp(params.low_freq_cut, 0.0f, 1.0f);

    // Broad low-Q resonators (zeta ~ 0.42-0.55) add body warmth WITHOUT fixed-pitch sine humming!
    const bool is_v10 = (tel.preset_index == 4 || tel.preset_index == 6);
    const bool is_lfa = (tel.preset_index == 6);
    const bool is_gt3 = (tel.preset_index == 7 || tel.preset_index == 8);
    const bool is_f1h = (tel.preset_index == 9);
    const bool is_12c = (tel.preset_index == 10);
    const bool is_cadi = (tel.preset_index == 11);
    const bool is_coy = (tel.preset_index == 12);
    float body_hz = is_lfa ? 132.0f : (tel.preset_index == 4 ? 115.0f : (is_gt3 ? 112.0f : (is_f1h ? 138.0f : (is_cadi ? 80.0f : (82.0f + 24.0f * std::min(1.5f, 3.0f / std::max(1.2f, tel.displacement_l)))))));
    float bark_hz = is_lfa ? 520.0f : (tel.preset_index == 4 ? 450.0f : (is_gt3 ? 535.0f : (is_f1h ? 580.0f : (is_12c ? 600.0f : (is_cadi ? 345.0f : (is_coy ? 375.0f : (tel.preset_index == 5 ? 540.0f : (tel.preset_index == 3 ? 320.0f : 430.0f))))))));
    float blk1_hz = is_v10 ? 245.0f : (is_gt3 ? 240.0f : (is_f1h ? 270.0f : 230.0f));
    float blk2_hz = is_v10 ? 670.0f : (is_gt3 ? 720.0f : (is_f1h ? 760.0f : 690.0f));

    const float w_air1 = tune_w(is_lfa ? 205.0f : (tel.preset_index == 4 ? 175.0f : (is_gt3 ? 155.0f : 125.0f)), sample_rate_), d_air1 = tune_d(w_air1, 0.42f);
    const float w_air2 = tune_w(is_lfa ? 490.0f : (tel.preset_index == 4 ? 420.0f : (is_gt3 ? 380.0f : 330.0f)), sample_rate_), d_air2 = tune_d(w_air2, 0.45f);
    const float w_body = tune_w(body_hz, sample_rate_), d_body = tune_d(w_body, 0.48f);
    const float w_bark = tune_w(bark_hz, sample_rate_), d_bark = tune_d(w_bark, 0.42f);
    const float w_blk1 = tune_w(blk1_hz, sample_rate_), d_blk1 = tune_d(w_blk1, 0.36f);
    const float w_blk2 = tune_w(blk2_hz, sample_rate_), d_blk2 = tune_d(w_blk2, 0.38f);
    const float w_cam  = tune_w(1350.0f, sample_rate_), d_cam  = tune_d(w_cam, 0.32f);

    const float blow_width_deg = (n_cyl >= 12) ? 28.0f : (is_v10 ? 31.0f : (is_gt3 ? 34.0f : (is_f1h ? 32.0f : ((n_cyl == 8) ? 31.0f : 36.0f))));
    const float ev_dur_deg = std::clamp(tel.exhaust_close_deg - tel.exhaust_open_deg, 180.0f, 270.0f);
    const float cyl_norm = (is_v10 ? 3.50f : (is_f1h ? 3.05f : ((n_cyl >= 10) ? 3.25f : ((n_cyl >= 6) ? 2.85f : 2.45f)))) / std::sqrt(static_cast<float>(n_cyl));
    const float h_pipe_mix = (tel.preset_index == 4) ? 0.12f : (is_lfa ? 0.16f : ((tel.preset_index == 3 || tel.preset_index == 1 || is_cadi) ? 0.16f : 0.30f));
    const float base_lp = (tel.preset_index == 4 || is_f1h) ? std::min(lp_alpha, 0.56f) : (is_lfa ? std::min(lp_alpha, 0.62f) : lp_alpha);
    const float refl_strength = 0.16f + 0.22f * conv_amt;

    // Detect sudden throttle lift from high boost for F1 turbo wastegate flutter chirp
    if (tel.turbo_hybrid && (prev_thr_bov_ - tel.throttle) > 0.14f && turbo_spool_ > 0.32f) {
        bov_env_ = std::min(1.0f, bov_env_ + 0.65f * turbo_spool_);
    }
    prev_thr_bov_ = tel.throttle;

    const float target_fuel_env = (tel.ignition_on && !tel.fuel_cut) ? 1.0f : 0.0f;

    for (int s = 0; s < total_samples; ++s) {
        rpm_smooth_ = 0.994 * rpm_smooth_ + 0.006 * static_cast<double>(tel.rpm);
        double rpm = rpm_smooth_;
        // Smooth ~75 ms decel blend into/out of fuel cut -> completely smooth overrun, zero cracks!
        fuel_env_ += (target_fuel_env - fuel_env_) * 0.00035f;
        thr_smooth_ += (tel.throttle - thr_smooth_) * 0.00075f;
        map_smooth_ += (tel.map_bar - map_smooth_) * 0.00085f;

        double d_deg = (rpm * 6.0 * static_cast<double>(tel.sim_speed_mult)) / static_cast<double>(sample_rate_);
        crank_deg_audio_ = std::fmod(crank_deg_audio_ + d_deg, 720.0);

        float engine_active = std::clamp(static_cast<float>((rpm - 12.0) / 80.0), 0.0f, 1.0f);
        if (tel.rpm < 15.0f && !tel.starter_active) engine_active = 0.0f;

        float coll_l_in = 0.0f, coll_r_in = 0.0f;
        float intake_pulse = 0.0f;
        float block_knock_drive = 0.0f;
        float cam_tick_drive = 0.0f;
        float comp_load_mod = 0.0f;
        int n_bank_l = 0, n_bank_r = 0;

        float prev_cl = coll_l_delay_[idx_cl_];
        float prev_cr = coll_r_delay_[idx_cr_];
        float prev_mid = midpipe_delay_[idx_mp_];

        for (int i = 0; i < n_cyl; ++i) {
            const std::size_t ui = static_cast<std::size_t>(i);
            double c_ang = std::fmod(crank_deg_audio_ + static_cast<double>(tel.crank_phase_deg[ui]), 720.0);
            if (c_ang < 0.0) c_ang += 720.0;

            // Update stroke-to-stroke dispersion strictly during silent closed-valve compression (c_ang = 265 deg)
            if (prev_c_ang_[ui] < 265.0 && c_ang >= 265.0) {
                rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
                float u1 = (static_cast<float>(rng_ & 0xFFFu) / 2048.0f) - 1.0f;
                float u2 = (static_cast<float>((rng_ >> 12) & 0xFFFu) / 2048.0f) - 1.0f;
                float chop = std::clamp(1.0f - static_cast<float>(rpm - 800.0) / 6500.0f, 0.52f, 1.0f);
                if (tel.preset_index == 4) chop *= 0.55f;
                cyl_cycle_gain_[ui] = cyl_static_trim_[ui] * (1.0f + 0.16f * chop * u1);
                cyl_cycle_phase_[ui] = 4.2f * chop * u2;
            }
            prev_c_ang_[ui] = c_ang;

            double d_evo = std::fmod(c_ang - (static_cast<double>(tel.exhaust_open_deg) + static_cast<double>(cyl_cycle_phase_[ui])), 720.0);
            if (d_evo < 0.0) d_evo += 720.0;

            // 1. Wide-harmonic exhaust blowdown shock + pumping dipole per cylinder
            float cyl_exh_src = 0.0f;
            float target_blow = std::max(0.25f, tel.cyl_blowdown_bar[ui]);
            blow_smooth_[ui] += (target_blow - blow_smooth_[ui]) * 0.0011f;
            float p_blow_bar = blow_smooth_[ui];
            // Balanced dynamic range: strong tactile idle -> punchy WOT climb -> rich non-silent rollback!
            float load_factor = std::clamp((p_blow_bar - 0.65f) * 0.34f, 0.0f, 1.45f) * fuel_env_;
            float pump_strength = 0.24f + 0.24f * std::clamp(map_smooth_, 0.15f, 1.25f);
            // Maintain rich overrun pulse grain so high-RPM rollback stays audible (~5 dB below climb, never silent!)
            float rpm_frac = std::clamp(static_cast<float>(rpm) / std::max(1000.0f, tel.redline_rpm), 0.0f, 1.0f);
            float overrun_shock = (1.0f - fuel_env_) * (0.58f + 0.68f * rpm_frac);

            if (d_evo < static_cast<double>(blow_width_deg)) {
                float u = static_cast<float>(d_evo / static_cast<double>(blow_width_deg));
                // Fast gas-choke snap + asymmetric harmonic ripple -> dense harmonic comb (2x..8x)
                float snap = (1.0f - std::exp(-24.0f * u)) * std::pow(1.0f - u, 1.65f) * 2.20f;
                // Deterministic combustion jet micro-ripple adds genuine fiery exhaust texture
                float jet_tex = 1.0f + 0.24f * std::sin(15.7f * u) * (1.0f - u);
                float pulse = snap * jet_tex;
                float nonlin = pulse + load_factor * 0.24f * pulse * pulse;
                cyl_exh_src += nonlin * (0.48f * fuel_env_ + overrun_shock + 0.92f * load_factor);
            }
            if (d_evo < static_cast<double>(ev_dur_deg)) {
                float v = static_cast<float>(d_evo / static_cast<double>(ev_dur_deg));
                // Richer harmonic pumping flow (avoids sterile sine sweep during decel!)
                float pump = 0.36f * std::sin(3.14159265f * v)
                           - 0.34f * std::sin(2.0f * 3.14159265f * v)
                           + 0.16f * std::sin(3.0f * 3.14159265f * v);
                cyl_exh_src += pump * pump_strength;
            }
            cyl_exh_src *= cyl_cycle_gain_[ui] * cyl_norm * engine_active;

            // Inject into individual primary header tube (preserve high-freq header crispness ~8 kHz!)
            auto& pbuf = prim_delay_[ui];
            std::size_t pidx = prim_idx_[ui];
            float p_out = pbuf[pidx];
            prim_lp_[ui] += 0.78f * (p_out - prim_lp_[ui]);
            float p_damped = prim_lp_[ui];

            bool bank_left = (n_cyl == 4 && tel.preset_index == 0)
                           ? (i == 0 || i == 3)
                           : (tel.bank_angle_deg[ui] < -1.0f || (std::abs(tel.bank_angle_deg[ui]) <= 1.0f && (i & 1) == 0));

            if (bank_left) {
                coll_l_in += p_damped;
                ++n_bank_l;
            } else {
                coll_r_in += p_damped;
                ++n_bank_r;
            }

            float coll_back = bank_left ? prev_cl : prev_cr;
            pbuf[pidx] = std::clamp(cyl_exh_src - refl_strength * coll_back, -5.0f, 5.0f);
            prim_idx_[ui] = (pidx + 1) % pbuf.size();

            // 2. Direct Mechanical Piston-Crankcase Impact near TDC (active on both combustion & high-RPM overrun!)
            if (rpm > 120.0) {
                double d_ign = std::fmod(c_ang - (357.0 + static_cast<double>(cyl_cycle_phase_[ui])), 720.0);
                if (d_ign < 0.0) d_ign += 720.0;
                if (d_ign < 18.0) {
                    float w = static_cast<float>(d_ign / 18.0);
                    float hammer = std::sin(3.14159265f * w);
                    hammer *= hammer;
                    float peak_bar = std::clamp(tel.cyl_peak_bar[ui], 8.0f, 95.0f);
                    float mech_w = 0.45f + 0.55f * fuel_env_;
                    block_knock_drive += hammer * (0.28f + 0.85f * (peak_bar / 65.0f)) * mech_w * cyl_cycle_gain_[ui];
                }
            }

            // 3. Deterministic Cam & Valve Seating Mechanical Texture
            if (d_evo < 7.0) {
                float u = static_cast<float>(d_evo / 7.0);
                cam_tick_drive += std::sin(3.14159265f * u);
            }
            double d_ivo = std::fmod(c_ang - static_cast<double>(tel.intake_open_deg), 720.0);
            if (d_ivo < 0.0) d_ivo += 720.0;
            if (d_ivo < 7.0) {
                float u = static_cast<float>(d_ivo / 7.0);
                cam_tick_drive += 0.8f * std::sin(3.14159265f * u);
            }

            // 4. Intake Suction Wave
            if (d_ivo < 180.0) {
                float t = static_cast<float>(d_ivo / 180.0);
                float suc = std::sin(3.14159265f * t);
                intake_pulse += suc * std::sqrt(suc);
            }

            // 5. Starter Compression Cadence
            if (c_ang > 220.0 && c_ang < 365.0) {
                comp_load_mod += static_cast<float>((c_ang - 220.0) / 145.0) * 0.14f;
            }
        }

        // Strict passive collector averages (guaranteed passive waveguide stability for any cylinder count)
        float cl_avg = coll_l_in / static_cast<float>(std::max(1, n_bank_l));
        float cr_avg = (n_bank_r > 0) ? (coll_r_in / static_cast<float>(n_bank_r)) : cl_avg;

        float h_den = 1.0f / (1.0f + h_pipe_mix + 0.18f);
        float junc_l = (cl_avg + h_pipe_mix * cr_avg - 0.18f * prev_mid) * h_den;
        float junc_r = (cr_avg + h_pipe_mix * cl_avg - 0.18f * prev_mid) * h_den;
        coll_l_delay_[idx_cl_] = std::clamp(junc_l, -5.0f, 5.0f);
        coll_r_delay_[idx_cr_] = std::clamp(junc_r, -5.0f, 5.0f);
        idx_cl_ = (idx_cl_ + 1) % coll_l_delay_.size();
        idx_cr_ = (idx_cr_ + 1) % coll_r_delay_.size();

        float coll_sum = 0.5f * (prev_cl + prev_cr);
        float tp_out = tailpipe_delay_[idx_tp_];

        mid_lp_ += 0.78f * (prev_mid - mid_lp_);
        midpipe_delay_[idx_mp_] = std::clamp((coll_sum - 0.18f * conv_amt * tp_out) * 0.86f, -5.0f, 5.0f);
        idx_mp_ = (idx_mp_ + 1) % midpipe_delay_.size();

        tail_lp_ += (0.72f + 0.20f * params.high_freq_boost) * (tp_out - tail_lp_);
        tailpipe_delay_[idx_tp_] = std::clamp((mid_lp_ * 0.86f - 0.16f * conv_amt * tail_lp_) * 0.88f, -5.0f, 5.0f);
        idx_tp_ = (idx_tp_ + 1) % tailpipe_delay_.size();

        float fwd_scale = 0.90f * std::sqrt(static_cast<float>(n_cyl));
        float merged = coll_sum * fwd_scale;
        float tail_sig = tail_lp_ * fwd_scale;

        // Tailpipe radiation derivative + direct collector pulse clarity (preserves full harmonic comb!)
        float p_rad = tail_sig - 0.62f * tail_prev_;
        tail_prev_ = tail_sig;

        // Natural 1x crank, 0.5x cam, and (for V10s) 2.5x bank-order warble + deeper overrun decel throb
        double cr_rad = crank_deg_audio_ * (3.14159265 / 180.0);
        float overrun_amt = 1.0f - fuel_env_;
        float bank_warble = (tel.preset_index == 4) ? (0.18f * static_cast<float>(std::sin(2.5 * cr_rad)))
                          : (is_lfa ? (0.14f * static_cast<float>(std::sin(2.5 * cr_rad))) : 0.0f);
        float crank_mod = 1.0f
                        + (0.18f + 0.14f * overrun_amt) * static_cast<float>(std::sin(cr_rad))
                        + (0.12f + 0.10f * overrun_amt) * static_cast<float>(std::cos(0.5 * cr_rad))
                        + bank_warble;
        float exh_direct = (0.72f * tail_sig + 0.55f * p_rad + 0.45f * merged) * crank_mod;

        // Broad low-Q warmth & bark (supports exh_direct rather than drowning it in fixed sine hum!)
        float body_res = step_modal(exh_direct, w_body, d_body, body_x_, body_v_);
        float bark_res = step_modal(p_rad + 0.35f * merged, w_bark, d_bark, bark_x_, bark_v_);

        float knock_scale = cyl_norm * engine_active;
        float blk1 = step_modal(block_knock_drive * knock_scale, w_blk1, d_blk1, blk1_x_, blk1_v_);
        float blk2 = step_modal(block_knock_drive * knock_scale, w_blk2, d_blk2, blk2_x_, blk2_v_);
        float cam_ring = step_modal(cam_tick_drive * cyl_norm * engine_active * (0.20f + 0.80f * static_cast<float>(rpm) / std::max(1000.0f, tel.redline_rpm)),
                                    w_cam, d_cam, cam_x_, cam_v_);

        // Throaty Helmholtz intake growl on open throttle
        float thr_drive = std::pow(std::clamp(thr_smooth_, 0.0f, 1.0f), 1.05f);
        float int_drive = intake_pulse * cyl_norm * thr_drive * engine_active * (0.45f + 0.55f * std::clamp(map_smooth_, 0.2f, 1.1f));
        float air1 = step_modal(int_drive, w_air1, d_air1, air1_x_, air1_v_);
        float air2 = step_modal(int_drive, w_air2, d_air2, air2_x_, air2_v_);
        float induction_voice = air1 * 0.38f + air2 * 0.22f + int_drive * 0.18f;

        float starter_sound = 0.0f;
        if (tel.starter_active) {
            float pitch_dip = std::max(0.55f, 1.0f - comp_load_mod);
            float st_freq = (225.0f + 0.24f * static_cast<float>(rpm)) * pitch_dip;
            starter_phase_ += (2.0f * 3.14159265f * st_freq) / static_cast<float>(sample_rate_);
            if (starter_phase_ > 6.2831853f) starter_phase_ -= 6.2831853f;
            starter_sound = (0.65f * std::sin(starter_phase_) + 0.30f * std::sin(2.0f * starter_phase_)) * 0.16f;
        }

        // Exhaust blend: direct waveguide harmonics + broad bass/bark + shock-steepened brassy rasp!
        float decel_bass = (n_cyl >= 10) ? 0.62f : 0.48f;
        float exh_core = exh_direct * (0.85f + 0.35f * params.high_freq_boost)
                       + body_res * (decel_bass + 0.32f * overrun_amt)
                       + bark_res * (0.22f + 0.24f * conv_amt + 0.20f * params.high_freq_boost);
        float steep = 0.08f + (0.08f + 0.16f * std::clamp(thr_smooth_, 0.0f, 1.0f)) * fuel_env_;
        float asym = exh_core + steep * (0.60f * exh_core * std::abs(exh_core) + 0.40f * exh_core * exh_core);
        nl_dc_ += 0.002f * ((asym - exh_core) - nl_dc_);
        float exh_shaped = asym - nl_dc_;

        // Straight-cut sequential transmission gear-tooth mesh whine (scales with RPM, selected gear, & load)
        float gear_whine = 0.0f;
        if (tel.straight_cut_gears && tel.active_gear > 0 && tel.clutch_engaged > 0.05f && rpm > 350.0) {
            float gear_mesh_scale = 0.28f + 0.032f * static_cast<float>(tel.active_gear - 1);
            float f_mesh = std::min(4600.0f, static_cast<float>(rpm) * gear_mesh_scale);
            gear_phase_ += (2.0f * 3.14159265f * f_mesh) / static_cast<float>(sample_rate_);
            if (gear_phase_ > 6.2831853f) gear_phase_ -= 6.2831853f;
            float rpm_gate = std::clamp(static_cast<float>((rpm - 350.0) / 1400.0), 0.0f, 1.0f);
            float load_mod = 0.38f + 0.62f * std::clamp(tel.drive_load_norm + 0.35f * thr_smooth_, 0.0f, 1.3f);
            float raw_mesh = 0.72f * std::sin(gear_phase_) + 0.28f * std::sin(2.0f * gear_phase_);
            gear_whine = raw_mesh * 0.11f * tel.gear_whine_gain * tel.clutch_engaged * rpm_gate * load_mod;
        }

        // F1 Turbo-Hybrid compressor spool whistle & BOV lift flutter (for Honda RA620H)
        float turbo_whistle = 0.0f;
        if (tel.turbo_hybrid && rpm > 800.0) {
            float target_spool = std::clamp((map_smooth_ - 0.70f) / 2.20f, 0.0f, 1.0f)
                               * std::clamp(static_cast<float>(rpm) / std::max(4000.0f, tel.redline_rpm * 0.72f), 0.12f, 1.0f);
            turbo_spool_ += (target_spool - turbo_spool_) * 0.0005f;
            float f_turbo = 1850.0f + 3300.0f * turbo_spool_;
            turbo_phase_ += (2.0f * 3.14159265f * f_turbo) / static_cast<float>(sample_rate_);
            if (turbo_phase_ > 6.2831853f) turbo_phase_ -= 6.2831853f;
            turbo_whistle = std::sin(turbo_phase_) * (0.048f * turbo_spool_) * engine_active;

            if (bov_env_ > 0.005f) {
                bov_lfo_ += (2.0f * 3.14159265f * 32.0f) / static_cast<float>(sample_rate_);
                if (bov_lfo_ > 6.2831853f) bov_lfo_ -= 6.2831853f;
                float flutter = 0.5f + 0.5f * std::sin(bov_lfo_);
                turbo_whistle += std::sin(turbo_phase_ * 0.72f) * bov_env_ * flutter * 0.065f;
                bov_env_ *= 0.99965f;
            }
        }

        float mech_voice = blk1 * 0.34f + blk2 * (0.18f + 0.12f * params.high_freq_boost) + cam_ring * 0.075f;

        float raw = exh_shaped
                  + induction_voice
                  + mech_voice
                  + gear_whine
                  + turbo_whistle
                  + starter_sound;

        // Keep full rich voice on overrun rollback while subtly warming edge (~0.78 -> 1.0)
        float decel_lp = base_lp * (0.78f + 0.22f * fuel_env_);
        lp_state_ += decel_lp * (raw - lp_state_);
        float hp = lp_state_ - prev_x_ + hp_alpha * hp_state_;
        prev_x_ = lp_state_;
        hp_state_ = hp;

        if (tel.rpm < 15.0f && !tel.starter_active) {
            lp_state_ *= 0.85f;
            hp_state_ *= 0.85f;
            body_x_ *= 0.88f; body_v_ *= 0.85f;
            bark_x_ *= 0.88f; bark_v_ *= 0.85f;
            blk1_x_ *= 0.86f; blk1_v_ *= 0.84f;
            blk2_x_ *= 0.86f; blk2_v_ *= 0.84f;
            air1_x_ *= 0.86f; air1_v_ *= 0.84f;
            air2_x_ *= 0.86f; air2_v_ *= 0.84f;
            cam_x_ *= 0.85f; cam_v_ *= 0.82f;
        }

        float out = std::tanh(hp * gain * 1.15f) * 0.86f;
        pcm_scratch_[static_cast<std::size_t>(s)] = out;
    }

    if (stream_) {
        SDL_PutAudioStreamData(stream_, pcm_scratch_.data(), total_samples * static_cast<int>(sizeof(float)));
    }

    std::size_t vis_n = vis_wave_.size();
    for (std::size_t k = 0; k < vis_n; ++k) {
        std::size_t idx = (k * pcm_scratch_.size()) / vis_n;
        vis_wave_[k] = std::clamp(pcm_scratch_[idx], -1.0f, 1.0f);
    }
}

} // namespace mf
