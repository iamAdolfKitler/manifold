#include "render/engine_renderer.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace mf {

namespace {

inline Color mix_col(Color a, Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        a.r + (b.r - a.r) * t,
        a.g + (b.g - a.g) * t,
        a.b + (b.b - a.b) * t,
        a.a + (b.a - a.a) * t
    };
}

} // namespace

void EngineRenderer::draw(Canvas2D& c, float vx, float vy, float vw, float vh, const ManifoldSession& session) {
    c.push_clip(vx + 2.0f, vy + 24.0f, vw - 4.0f, vh - 26.0f);

    const auto& eng = session.engine();
    const auto& spec = eng.spec();
    const auto& cyls = eng.cylinders();
    auto tel = eng.telemetry();

    const float r = static_cast<float>(0.5 * spec.stroke_m);
    const float L = static_cast<float>(spec.conrod_length_m);
    const float bore = static_cast<float>(spec.bore_m);
    const float clear_h = static_cast<float>(eng.clearance_volume_m3() / (0.25 * 3.14159265 * spec.bore_m * spec.bore_m));

    bool wide_boxer = false;
    for (double b : spec.bank_angle_deg) {
        if (std::abs(b) > 70.0) wide_boxer = true;
    }

    if (session.view_all_cylinders || (spec.num_cylinders <= 4 && !wide_boxer)) {
        // Multi-cylinder inline / side-by-side bay view
        int n = std::max(1, static_cast<int>(cyls.size()));
        float avail_w = vw - 36.0f;
        float col_w = std::min(110.0f, avail_w / static_cast<float>(n));
        float total_w = col_w * n;
        float x_start = vx + 0.5f * (vw - total_w) + 0.5f * col_w;

        float max_y_m = r + L + clear_h + 0.35f * bore;
        float min_y_m = -r * 1.45f;
        float scale = std::min((vh - 76.0f) / (max_y_m - min_y_m), (col_w * 0.72f) / bore);
        float crank_y = vy + vh - 34.0f - (-min_y_m * scale);

        // Shared crankshaft main rail
        c.fill_rect(x_start - 0.45f * col_w, crank_y - 6.0f, total_w - 0.1f * col_w, 12.0f, {0.20f, 0.22f, 0.26f, 1.0f}, 4.0f);

        for (int i = 0; i < n; ++i) {
            const auto& cs = cyls[static_cast<std::size_t>(i)];
            float cx = x_start + i * col_w;
            float hw_px = 0.48f * bore * scale;
            float piston_h_px = std::max(16.0f, 0.42f * bore * scale);
            float liner_top_y = crank_y - (r + L + clear_h + 0.04f * bore) * scale;
            float liner_bot_y = crank_y - (L - r - 0.48f * bore) * scale;

            // Chamber gas color
            float temp_t = std::clamp(static_cast<float>((cs.temperature_k - 320.0) / 2200.0), 0.0f, 1.0f);
            Color gas_col{0.08f, 0.10f, 0.14f, 0.95f};
            if (cs.intake_lift_norm > 0.05) {
                gas_col = mix_col(gas_col, {0.14f, 0.44f, 0.76f, 0.9f}, static_cast<float>(cs.intake_lift_norm) * 0.75f);
            }
            if (temp_t > 0.08f) {
                gas_col = mix_col(gas_col, {0.98f, 0.48f, 0.12f, 0.95f}, std::min(1.0f, temp_t * 1.25f));
            }
            if (session.cyl_fire_glow()[static_cast<std::size_t>(i)] > 0.45f) {
                gas_col = mix_col(gas_col, {1.0f, 0.85f, 0.55f, 1.0f}, (session.cyl_fire_glow()[static_cast<std::size_t>(i)] - 0.45f) * 1.4f);
            }

            float pist_top_y = crank_y - static_cast<float>(cs.piston_pos_m) * scale;
            // Block outer jacket
            c.fill_rect(cx - hw_px - 5.0f, liner_top_y - 4.0f, 2.0f * hw_px + 10.0f, liner_bot_y - liner_top_y + 4.0f, {0.16f, 0.18f, 0.21f, 1.0f}, 3.0f);
            // Cylinder bore cavity + gas glow above piston
            c.fill_rect(cx - hw_px, liner_top_y, 2.0f * hw_px, liner_bot_y - liner_top_y, {0.06f, 0.07f, 0.09f, 1.0f});
            c.fill_rect(cx - hw_px, liner_top_y, 2.0f * hw_px, std::max(2.0f, pist_top_y - liner_top_y), gas_col);

            // Intake (left) & Exhaust (right) valves + plumes
            float in_drop = static_cast<float>(cs.intake_lift_norm) * 0.20f * bore * scale;
            float ex_drop = static_cast<float>(cs.exhaust_lift_norm) * 0.20f * bore * scale;
            if (cs.intake_lift_norm > 0.02) {
                c.fill_circle(cx - 0.42f * hw_px, liner_top_y + 2.0f + in_drop * 0.5f, 0.35f * hw_px,
                              {0.25f, 0.65f, 0.98f, static_cast<float>(0.45 * cs.intake_lift_norm)});
            }
            if (cs.exhaust_lift_norm > 0.02) {
                c.fill_circle(cx + 0.42f * hw_px, liner_top_y + 2.0f + ex_drop * 0.5f, 0.35f * hw_px,
                              {1.0f, 0.48f, 0.14f, static_cast<float>(0.55 * cs.exhaust_lift_norm)});
            }
            // Valve stems & heads
            c.line(cx - 0.42f * hw_px, liner_top_y - 12.0f, cx - 0.42f * hw_px, liner_top_y + in_drop, {0.35f, 0.72f, 0.96f, 1.0f}, 2.5f);
            c.line(cx - 0.66f * hw_px, liner_top_y + in_drop, cx - 0.18f * hw_px, liner_top_y + in_drop, {0.55f, 0.85f, 1.0f, 1.0f}, 3.2f);
            c.line(cx + 0.42f * hw_px, liner_top_y - 12.0f, cx + 0.42f * hw_px, liner_top_y + ex_drop, {0.96f, 0.55f, 0.25f, 1.0f}, 2.5f);
            c.line(cx + 0.18f * hw_px, liner_top_y + ex_drop, cx + 0.66f * hw_px, liner_top_y + ex_drop, {1.0f, 0.72f, 0.42f, 1.0f}, 3.2f);

            // Spark plug flash
            if (session.ignition_on && cs.cycle_angle_deg >= (360.0 - session.spark_advance_deg) && cs.cycle_angle_deg < 385.0) {
                c.fill_circle(cx, liner_top_y + 4.0f, 6.0f, {1.0f, 0.95f, 0.70f, 0.95f});
            }

            // Crankpin & conrod
            float ph_rad = static_cast<float>((cs.cycle_angle_deg) * (3.14159265 / 180.0));
            float pin_x = cx + r * std::sin(ph_rad) * scale;
            float pin_y = crank_y - r * std::cos(ph_rad) * scale;
            float wrist_y = pist_top_y + 0.48f * piston_h_px;

            // Crank counterweight disc
            float opp_x = cx - r * 0.92f * std::sin(ph_rad) * scale;
            float opp_y = crank_y + r * 0.92f * std::cos(ph_rad) * scale;
            c.fill_capsule(cx, crank_y, opp_x, opp_y, std::max(6.0f, 0.24f * bore * scale), {0.26f, 0.29f, 0.34f, 1.0f});
            c.fill_capsule(cx, crank_y, pin_x, pin_y, std::max(3.5f, 0.12f * bore * scale), {0.42f, 0.46f, 0.52f, 1.0f});
            // Conrod
            c.fill_capsule(pin_x, pin_y, cx, wrist_y, std::max(3.0f, 0.09f * bore * scale), {0.62f, 0.66f, 0.72f, 1.0f});
            // Piston body + compression rings
            c.fill_rect(cx - hw_px + 1.5f, pist_top_y, 2.0f * hw_px - 3.0f, piston_h_px, {0.78f, 0.81f, 0.86f, 1.0f}, 2.5f);
            c.line(cx - hw_px + 2.0f, pist_top_y + 3.0f, cx + hw_px - 2.0f, pist_top_y + 3.0f, {0.25f, 0.28f, 0.32f, 1.0f}, 1.5f);
            c.line(cx - hw_px + 2.0f, pist_top_y + 6.5f, cx + hw_px - 2.0f, pist_top_y + 6.5f, {0.25f, 0.28f, 0.32f, 1.0f}, 1.5f);
            c.fill_circle(cx, wrist_y, std::max(3.0f, 0.11f * bore * scale), {0.20f, 0.22f, 0.26f, 1.0f});
            c.fill_circle(pin_x, pin_y, std::max(3.5f, 0.13f * bore * scale), {0.88f, 0.52f, 0.22f, 1.0f});
            c.fill_circle(cx, crank_y, std::max(4.5f, 0.15f * bore * scale), {0.85f, 0.87f, 0.90f, 1.0f});

            char lbl[16];
            std::snprintf(lbl, sizeof(lbl), "C%d", i + 1);
            c.text_centered(cx, liner_top_y - 24.0f, lbl, 10.5f, {0.58f, 0.62f, 0.68f, 1.0f});
        }
    } else {
        // Classic End-On Multi-Bank Cutaway (V6 / V8 / V10 / V12 / Boxer) matching the iconic reference centerpiece!
        float max_rad_m = r + L + clear_h + 0.38f * bore;
        float scale = std::min((vw - 64.0f) / (2.0f * max_rad_m), (vh - 64.0f) / (wide_boxer ? (1.45f * max_rad_m) : (1.55f * max_rad_m)));
        float crank_x = vx + 0.5f * vw;
        float crank_y = wide_boxer ? (vy + 0.54f * vh) : (vy + vh * 0.69f);

        // Draw unique bank housings first so all cylinder bores cleanly sit behind moving parts
        std::vector<double> seen_banks;
        for (double bdeg : spec.bank_angle_deg) {
            bool dup = false;
            for (double sb : seen_banks) {
                if (std::abs(sb - bdeg) < 1.0) { dup = true; break; }
            }
            if (!dup) seen_banks.push_back(bdeg);
        }

        float hw_px = 0.48f * bore * scale;
        float piston_h_px = std::max(14.0f, 0.38f * bore * scale);
        float top_d = (r + L + clear_h + 0.04f * bore) * scale;
        float bot_d = (L - r - 0.36f * bore) * scale;

        auto to_screen = [&](double bank_rad, float lx, float ly) -> Float2 {
            float cb = static_cast<float>(std::cos(bank_rad));
            float sb = static_cast<float>(std::sin(bank_rad));
            float wx = lx * cb + ly * sb;
            float wy = -lx * sb + ly * cb;
            return {crank_x + wx, crank_y - wy};
        };

        // Cylinder block housings & liners
        for (double bdeg : seen_banks) {
            double brad = bdeg * (3.14159265 / 180.0);
            Float2 b0 = to_screen(brad, -hw_px - 6.0f, bot_d);
            Float2 b1 = to_screen(brad, +hw_px + 6.0f, bot_d);
            Float2 b2 = to_screen(brad, +hw_px + 6.0f, top_d + 6.0f);
            Float2 b3 = to_screen(brad, -hw_px - 6.0f, top_d + 6.0f);
            c.fill_quad(b0, b1, b2, b3, {0.16f, 0.18f, 0.22f, 1.0f});

            Float2 i0 = to_screen(brad, -hw_px, bot_d);
            Float2 i1 = to_screen(brad, +hw_px, bot_d);
            Float2 i2 = to_screen(brad, +hw_px, top_d);
            Float2 i3 = to_screen(brad, -hw_px, top_d);
            c.fill_quad(i0, i1, i2, i3, {0.06f, 0.07f, 0.09f, 1.0f});
        }

        // Crankcase main outer ring
        float cc_r = (r * 1.45f) * scale;
        c.fill_circle(crank_x, crank_y, cc_r + 8.0f, {0.14f, 0.16f, 0.20f, 1.0f});
        c.fill_circle(crank_x, crank_y, cc_r, {0.07f, 0.08f, 0.10f, 1.0f});

        // Draw chambers, pistons, valves & spark from front-most cylinder to back (or back to front)
        for (int i = static_cast<int>(cyls.size()) - 1; i >= 0; --i) {
            const auto& cs = cyls[static_cast<std::size_t>(i)];
            double bdeg = (static_cast<std::size_t>(i) < spec.bank_angle_deg.size()) ? spec.bank_angle_deg[static_cast<std::size_t>(i)] : 0.0;
            double brad = bdeg * (3.14159265 / 180.0);

            float pist_d = static_cast<float>(cs.piston_pos_m) * scale;
            float temp_t = std::clamp(static_cast<float>((cs.temperature_k - 320.0) / 2200.0), 0.0f, 1.0f);
            Color gas_col{0.08f, 0.10f, 0.14f, 0.45f};
            if (cs.intake_lift_norm > 0.05) {
                gas_col = mix_col(gas_col, {0.14f, 0.48f, 0.82f, 0.65f}, static_cast<float>(cs.intake_lift_norm));
            }
            if (temp_t > 0.08f) {
                gas_col = mix_col(gas_col, {0.98f, 0.48f, 0.12f, 0.80f}, std::min(1.0f, temp_t * 1.3f));
            }
            if (session.cyl_fire_glow()[static_cast<std::size_t>(i)] > 0.45f) {
                gas_col = mix_col(gas_col, {1.0f, 0.85f, 0.50f, 0.90f}, (session.cyl_fire_glow()[static_cast<std::size_t>(i)] - 0.45f) * 1.4f);
            }

            // Chamber gas volume fill
            if (top_d > pist_d) {
                Float2 g0 = to_screen(brad, -hw_px + 1.0f, pist_d);
                Float2 g1 = to_screen(brad, +hw_px - 1.0f, pist_d);
                Float2 g2 = to_screen(brad, +hw_px - 1.0f, top_d);
                Float2 g3 = to_screen(brad, -hw_px + 1.0f, top_d);
                c.fill_quad(g0, g1, g2, g3, gas_col);
            }

            // Valves in cylinder head
            float in_drop = static_cast<float>(cs.intake_lift_norm) * 0.16f * bore * scale;
            float ex_drop = static_cast<float>(cs.exhaust_lift_norm) * 0.16f * bore * scale;
            Float2 iv0 = to_screen(brad, -0.62f * hw_px, top_d - in_drop);
            Float2 iv1 = to_screen(brad, -0.18f * hw_px, top_d - in_drop);
            Float2 ev0 = to_screen(brad, +0.18f * hw_px, top_d - ex_drop);
            Float2 ev1 = to_screen(brad, +0.62f * hw_px, top_d - ex_drop);
            c.line(iv0.x, iv0.y, iv1.x, iv1.y, {0.42f, 0.82f, 1.0f, 0.95f}, 2.6f);
            c.line(ev0.x, ev0.y, ev1.x, ev1.y, {1.0f, 0.62f, 0.25f, 0.95f}, 2.6f);

            // Crank throw & counterweight + connecting rod + piston
            float pin_x = crank_x + static_cast<float>(cs.crank_pin_x_m) * scale;
            float pin_y = crank_y - static_cast<float>(cs.crank_pin_y_m) * scale;
            float opp_x = crank_x - static_cast<float>(cs.crank_pin_x_m) * 0.90f * scale;
            float opp_y = crank_y + static_cast<float>(cs.crank_pin_y_m) * 0.90f * scale;
            float wrist_d = pist_d - 0.45f * piston_h_px;
            Float2 wrist = to_screen(brad, 0.0f, wrist_d);

            float fade = 0.55f + 0.45f * (1.0f - static_cast<float>(i) / std::max(1, static_cast<int>(cyls.size())));
            c.fill_capsule(crank_x, crank_y, opp_x, opp_y, std::max(6.0f, 0.22f * bore * scale), {0.22f * fade, 0.24f * fade, 0.28f * fade, 0.85f});
            c.fill_capsule(crank_x, crank_y, pin_x, pin_y, std::max(3.5f, 0.11f * bore * scale), {0.42f * fade, 0.45f * fade, 0.50f * fade, 0.92f});
            c.fill_capsule(pin_x, pin_y, wrist.x, wrist.y, std::max(3.0f, 0.08f * bore * scale), {0.62f * fade, 0.66f * fade, 0.72f * fade, 0.92f});

            // Piston
            Float2 p0 = to_screen(brad, -hw_px + 2.0f, pist_d - piston_h_px);
            Float2 p1 = to_screen(brad, +hw_px - 2.0f, pist_d - piston_h_px);
            Float2 p2 = to_screen(brad, +hw_px - 2.0f, pist_d);
            Float2 p3 = to_screen(brad, -hw_px + 2.0f, pist_d);
            c.fill_quad(p0, p1, p2, p3, {0.80f * fade, 0.83f * fade, 0.88f * fade, 0.96f});

            c.fill_circle(wrist.x, wrist.y, std::max(2.5f, 0.10f * bore * scale), {0.20f, 0.22f, 0.26f, 0.95f});
            c.fill_circle(pin_x, pin_y, std::max(3.2f, 0.12f * bore * scale), {0.92f, 0.52f, 0.20f, 0.95f});
        }

        // Main crank center bearing + subtle crank angle indicator
        c.fill_circle(crank_x, crank_y, std::max(5.5f, 0.17f * bore * scale), {0.88f, 0.90f, 0.93f, 1.0f});
        c.stroke_circle(crank_x, crank_y, std::max(8.5f, 0.26f * bore * scale), {0.35f, 0.38f, 0.44f, 0.9f}, 1.5f);
    }

    // Top-right subtle crank readout badge inside visualizer
    char angle_buf[48];
    std::snprintf(angle_buf, sizeof(angle_buf), "CRANK: %3.0f DEG", tel.crank_angle_deg);
    c.text_right(vx + vw - 14.0f, vy + vh - 22.0f, angle_buf, 10.5f, {0.50f, 0.54f, 0.60f, 1.0f});

    c.pop_clip();
}

} // namespace mf
