#include "render/canvas_2d.hpp"
#include "sim/audio_synth.hpp"
#include "sim/manifold_session.hpp"
#include "ui/cockpit_ui.hpp"

#include <SDL3/SDL.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace mf;

int main(int argc, char** argv) {
    int smoke_test_frames = 0;
    int cli_preset = 3; // Showcase 5.2L V8 or override with --preset 0..5
    bool no_audio = false;
    bool cli_dyno = false;
    bool test_behavior = false;
    float cli_throttle = -1.0f;
    std::string screenshot_path;
    std::string dump_wav_dir;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke-test") == 0 && i + 1 < argc) {
            smoke_test_frames = std::stoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--preset") == 0 && i + 1 < argc) {
            cli_preset = std::stoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshot_path = argv[++i];
        } else if (std::strcmp(argv[i], "--dump-wav") == 0 && i + 1 < argc) {
            dump_wav_dir = argv[++i];
        } else if (std::strcmp(argv[i], "--throttle") == 0 && i + 1 < argc) {
            cli_throttle = std::clamp(std::stof(argv[++i]), 0.0f, 1.0f);
        } else if (std::strcmp(argv[i], "--dyno") == 0) {
            cli_dyno = true;
        } else if (std::strcmp(argv[i], "--test-behavior") == 0) {
            test_behavior = true;
        } else if (std::strcmp(argv[i], "--no-audio") == 0) {
            no_audio = true;
        }
    }

    Uint32 sdl_subsystems = SDL_INIT_VIDEO | (no_audio ? 0u : SDL_INIT_AUDIO);
    if (!SDL_Init(sdl_subsystems)) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_WindowFlags wflags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (smoke_test_frames > 0) wflags |= SDL_WINDOW_HIDDEN;

    SDL_Window* window = SDL_CreateWindow("Manifold - Engine Simulator", 1440, 860, wflags);
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    Canvas2D canvas;
    if (!canvas.init(window)) {
        std::cerr << "Canvas2D::init failed\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    EngineAudioSynth audio;
    if (!no_audio) {
        audio.init(44100);
    }

    ManifoldSession session;
    session.select_preset(cli_preset, true);
    if (cli_dyno) session.start_dyno_sweep();
    if (cli_throttle >= 0.0f) session.throttle = cli_throttle;

    if (test_behavior) {
        // Automated headless physics + audio silence + starter crank + fast decel check across all 6 presets
        const auto& presets = get_engine_presets();
        for (int pi = 0; pi < static_cast<int>(presets.size()); ++pi) {
            session.select_preset(pi, false); // Start at 0 RPM!
            session.ignition_on = false;
            session.starter_on = false;
            session.throttle = 0.65;
            session.update(1.0f / 60.0f);
            audio.synthesize_frame(session.audio_telemetry(), 1.0f / 60.0f, session.audio_params);
            float peak_silent = 0.0f;
            for (float s : audio.recent_waveform()) peak_silent = std::max(peak_silent, std::abs(s));

            // Now flip Ignition ON and hold Starter for up to 1.2s until caught
            session.ignition_on = true;
            session.starter_on = true;
            session.throttle = 0.0;
            for (int f = 0; f < 55; ++f) session.update(1.0f / 60.0f);
            double crank_rpm = session.engine().telemetry().rpm;
            session.starter_on = false;
            for (int f = 0; f < 60; ++f) session.update(1.0f / 60.0f);
            double idle_caught_rpm = session.engine().telemetry().rpm;

            // Run idle -> WOT rev -> coastdown while measuring true 44.1 kHz PCM metrics
            std::vector<float> wav_buf;
            auto append_pcm = [&](const std::vector<float>& p) {
                if (!dump_wav_dir.empty()) wav_buf.insert(wav_buf.end(), p.begin(), p.end());
            };

            float idle_audio_peak = 0.0f;
            for (int f = 0; f < 30; ++f) {
                session.update(1.0f / 60.0f);
                audio.synthesize_frame(session.audio_telemetry(), 1.0f / 60.0f, session.audio_params);
                append_pcm(audio.last_pcm());
                for (float s : audio.last_pcm()) idle_audio_peak = std::max(idle_audio_peak, std::abs(s));
            }

            session.throttle = 1.0;
            float rev_audio_peak = 0.0f;
            for (int f = 0; f < 45; ++f) {
                session.update(1.0f / 60.0f);
                audio.synthesize_frame(session.audio_telemetry(), 1.0f / 60.0f, session.audio_params);
                append_pcm(audio.last_pcm());
                if (f > 25) {
                    for (float s : audio.last_pcm()) rev_audio_peak = std::max(rev_audio_peak, std::abs(s));
                }
            }
            double rev_peak_rpm = session.engine().telemetry().rpm;
            session.throttle = 0.0;
            float decel_peak = 0.0f;
            float decel_max_step = 0.0f;
            for (int f = 0; f < 72; ++f) {
                session.update(1.0f / 60.0f);
                audio.synthesize_frame(session.audio_telemetry(), 1.0f / 60.0f, session.audio_params);
                append_pcm(audio.last_pcm());
                if (f >= 2 && f < 24) {
                    const auto& w = audio.last_pcm();
                    for (std::size_t k = 1; k < w.size(); ++k) {
                        decel_peak = std::max(decel_peak, std::abs(w[k]));
                        decel_max_step = std::max(decel_max_step, std::abs(w[k] - w[k - 1]));
                    }
                }
            }
            double coast_rpm = session.engine().telemetry().rpm;

            if (!dump_wav_dir.empty() && !wav_buf.empty()) {
                std::string path = dump_wav_dir + "/" + presets[static_cast<std::size_t>(pi)].id + ".wav";
                std::ofstream ofs(path, std::ios::binary);
                if (ofs) {
                    std::uint32_t sr = static_cast<std::uint32_t>(audio.sample_rate());
                    std::uint32_t data_bytes = static_cast<std::uint32_t>(wav_buf.size() * 2);
                    std::uint32_t riff_size = 36 + data_bytes;
                    std::uint16_t one = 1, ch = 1, bits = 16, block = 2;
                    std::uint32_t fmt_sz = 16, byte_rate = sr * 2;
                    ofs.write("RIFF", 4); ofs.write(reinterpret_cast<const char*>(&riff_size), 4);
                    ofs.write("WAVEfmt ", 8); ofs.write(reinterpret_cast<const char*>(&fmt_sz), 4);
                    ofs.write(reinterpret_cast<const char*>(&one), 2); ofs.write(reinterpret_cast<const char*>(&ch), 2);
                    ofs.write(reinterpret_cast<const char*>(&sr), 4); ofs.write(reinterpret_cast<const char*>(&byte_rate), 4);
                    ofs.write(reinterpret_cast<const char*>(&block), 2); ofs.write(reinterpret_cast<const char*>(&bits), 2);
                    ofs.write("data", 4); ofs.write(reinterpret_cast<const char*>(&data_bytes), 4);
                    for (float sample : wav_buf) {
                        std::int16_t i16 = static_cast<std::int16_t>(std::clamp(sample, -1.0f, 1.0f) * 32760.0f);
                        ofs.write(reinterpret_cast<const char*>(&i16), 2);
                    }
                }
            }

            std::cout << "[Behavior] " << presets[static_cast<std::size_t>(pi)].short_name
                      << " | SilentPeak=" << peak_silent
                      << " | CrankRPM=" << crank_rpm
                      << " | CaughtRPM=" << idle_caught_rpm
                      << " | RevPeakRPM=" << rev_peak_rpm
                      << " | Coast1.2sRPM=" << coast_rpm
                      << " | IdleAudio=" << idle_audio_peak
                      << " | RevAudio=" << rev_audio_peak
                      << " | DecelAudio=" << decel_peak
                      << " | DecelMaxStep=" << decel_max_step << "\n";
        }

        // Verify V12 1st->2nd gear shift locks crisply (zero 4-5s rubberband!)
        session.select_preset(5, true);
        session.gear = 1;
        session.clutch = 1.0;
        session.throttle = 1.0;
        for (int f = 0; f < 180; ++f) session.update(1.0f / 60.0f); // Launch & accel 3.0s in 1st
        double pre_shift_rpm = session.engine().telemetry().rpm;
        double pre_mph = session.vehicle_speed_ms * 2.23694;
        session.gear = 2;
        for (int f = 0; f < 9; ++f) session.update(1.0f / 60.0f); // 0.15s after shift
        double post_015_rpm = session.engine().telemetry().rpm;
        for (int f = 0; f < 9; ++f) session.update(1.0f / 60.0f); // 0.30s after shift
        double post_030_rpm = session.engine().telemetry().rpm;
        double post_mph = session.vehicle_speed_ms * 2.23694;
        std::cout << "[ShiftTest V12 1->2] PreRPM=" << pre_shift_rpm
                  << " (" << pre_mph << " MPH)"
                  << " -> +0.15sRPM=" << post_015_rpm
                  << " -> +0.30sRPM=" << post_030_rpm
                  << " (" << post_mph << " MPH)\n";

        audio.shutdown();
        canvas.shutdown();
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 0;
    }

    CockpitUI ui;
    auto t_prev = std::chrono::steady_clock::now();
    float fps_smooth = 60.0f;
    bool running = true;
    int frame_count = 0;

    while (running) {
        auto t_now = std::chrono::steady_clock::now();
        float frame_dt = std::clamp(std::chrono::duration<float>(t_now - t_prev).count(), 0.001f, 0.04f);
        t_prev = t_now;
        fps_smooth = 0.92f * fps_smooth + 0.08f * (1.0f / std::max(frame_dt, 1e-4f));

        int win_w_i = 1440, win_h_i = 860;
        SDL_GetWindowSize(window, &win_w_i, &win_h_i);
        int pix_w_i = win_w_i, pix_h_i = win_h_i;
        SDL_GetWindowSizeInPixels(window, &pix_w_i, &pix_h_i);
        float win_w = static_cast<float>(win_w_i);
        float win_h = static_cast<float>(win_h_i);
        float dpi = static_cast<float>(pix_w_i) / std::max(win_w, 1.0f);

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                ui.handle_mouse_down(ev.button.x, ev.button.y, ev.button.button, win_w, win_h, session);
            } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                ui.handle_mouse_up(session);
            } else if (ev.type == SDL_EVENT_MOUSE_MOTION) {
                ui.handle_mouse_move(ev.motion.x, ev.motion.y, win_w, win_h, session);
            } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                switch (ev.key.key) {
                    case SDLK_I: session.ignition_on = !session.ignition_on; break;
                    case SDLK_S: session.starter_on = true; break;
                    case SDLK_D: session.dyno_on = !session.dyno_on; session.dyno_sweeping = false; break;
                    case SDLK_H: session.dyno_hold = !session.dyno_hold; break;
                    case SDLK_M: session.audio_params.muted = !session.audio_params.muted; break;
                    case SDLK_V: session.view_all_cylinders = !session.view_all_cylinders; break;
                    case SDLK_R: session.reset(true); break;
                    case SDLK_SPACE: session.throttle = 0.85; break;
                    case SDLK_Z:
                    case SDLK_BACKSPACE: session.throttle = 0.0; session.dyno_sweeping = false; break;
                    case SDLK_UP:   session.gear = std::min(session.preset().num_gears, session.gear + 1); break;
                    case SDLK_DOWN: session.gear = std::max(0, session.gear - 1); break;
                    case SDLK_1: case SDLK_2: case SDLK_3:
                    case SDLK_4: case SDLK_5: case SDLK_6:
                    case SDLK_7: case SDLK_8: case SDLK_9:
                        session.select_preset(static_cast<int>(ev.key.key - SDLK_1), true);
                        break;
                    case SDLK_0: session.select_preset(9, true); break;
                    case SDLK_MINUS: session.select_preset(10, true); break;
                    case SDLK_EQUALS: session.select_preset(11, true); break;
                    case SDLK_LEFTBRACKET:
                        session.select_preset((session.preset_index() + static_cast<int>(get_engine_presets().size()) - 1) % static_cast<int>(get_engine_presets().size()), true);
                        break;
                    case SDLK_RIGHTBRACKET:
                        session.select_preset((session.preset_index() + 1) % static_cast<int>(get_engine_presets().size()), true);
                        break;
                    default: break;
                }
            } else if (ev.type == SDL_EVENT_KEY_UP) {
                if (ev.key.key == SDLK_S) session.starter_on = false;
                if (ev.key.key == SDLK_SPACE) session.throttle = 0.0;
            }
        }

        // Progressive throttle open (W) and throttle reducer (Q)
        const bool* kbd = SDL_GetKeyboardState(nullptr);
        if (kbd[SDL_SCANCODE_W]) {
            session.throttle = std::min(1.0, session.throttle + frame_dt * 1.4);
            session.dyno_sweeping = false;
        }
        if (kbd[SDL_SCANCODE_Q]) {
            session.throttle = std::max(0.0, session.throttle - frame_dt * 1.6);
            session.dyno_sweeping = false;
        }

        float sim_step_dt = (smoke_test_frames > 0) ? (1.0f / 60.0f) : frame_dt;
        session.update(sim_step_dt);
        audio.synthesize_frame(session.audio_telemetry(), sim_step_dt, session.audio_params);

        std::string cap_now;
        if (!screenshot_path.empty() && ((smoke_test_frames > 0 && frame_count + 1 == smoke_test_frames) || (smoke_test_frames == 0 && frame_count == 2))) {
            cap_now = screenshot_path;
        }

        canvas.begin_frame(win_w, win_h, dpi);
        ui.draw(canvas, win_w, win_h, fps_smooth, session, audio);
        canvas.end_frame_and_present(window, cap_now);

        ++frame_count;
        if (smoke_test_frames > 0 && frame_count >= smoke_test_frames) {
            auto t = session.engine().telemetry();
            std::cout << "Manifold smoke test completed " << frame_count << " frames | "
                      << session.preset().short_name
                      << " | RPM=" << t.rpm
                      << " | Torque=" << (t.brake_torque_nm * 0.73756) << " lb-ft"
                      << " | Power=" << (t.brake_power_kw * 1.34102) << " hp\n";
            running = false;
        }
    }

    audio.shutdown();
    canvas.shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
