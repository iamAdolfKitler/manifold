#include "render/canvas_2d.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>

namespace mf {

namespace {

inline constexpr const char* kCanvasShaderMSL = R"MSL(
#include <metal_stdlib>
using namespace metal;

struct CanvasUniforms {
    float2 screen_size;
    float2 pad;
};

struct VertIn {
    float2 pos      [[attribute(0)]];
    float2 uv       [[attribute(1)]];
    float4 col      [[attribute(2)]];
    float4 p01      [[attribute(3)]]; // x=p0.x, y=p0.y, z=p1.x, w=p1.y
    float2 rad_mode [[attribute(4)]]; // x=radius, y=mode_val
};

struct VertOut {
    float4 clip_pos [[position]];
    float2 lpos;
    float2 uv;
    float4 col;
    float4 p01;
    float2 rad_mode;
};

float sd_round_box(float2 p, float2 b, float r) {
    float2 q = abs(p) - b + r;
    return length(max(q, 0.0f)) + min(max(q.x, q.y), 0.0f) - r;
}

float sd_segment(float2 p, float2 a, float2 b) {
    float2 pa = p - a, ba = b - a;
    float denom = max(dot(ba, ba), 1e-6f);
    float h = clamp(dot(pa, ba) / denom, 0.0f, 1.0f);
    return length(pa - ba * h);
}

vertex VertOut canvas_vert(VertIn in [[stage_in]], constant CanvasUniforms& u [[buffer(0)]]) {
    VertOut out;
    float ndc_x = (in.pos.x / max(u.screen_size.x, 1.0f)) * 2.0f - 1.0f;
    float ndc_y = 1.0f - (in.pos.y / max(u.screen_size.y, 1.0f)) * 2.0f;
    out.clip_pos = float4(ndc_x, ndc_y, 0.0f, 1.0f);
    out.lpos = in.pos;
    out.uv = in.uv;
    out.col = in.col;
    out.p01 = in.p01;
    out.rad_mode = in.rad_mode;
    return out;
}

fragment float4 canvas_frag(
    VertOut in [[stage_in]],
    texture2d<float> font_tex [[texture(0)]],
    sampler font_smp [[sampler(0)]])
{
    float4 tex_c = font_tex.sample(font_smp, in.uv);
    float mode = in.rad_mode.y;
    float alpha = in.col.a * tex_c.a;

    if (mode > 0.5f) {
        // SDF Rounded Box (mode = 1.0 => filled, >1.01 => border thickness = mode - 1.0)
        float2 c = in.p01.xy;
        float2 hs = in.p01.zw;
        float r = in.rad_mode.x;
        float d = sd_round_box(in.lpos - c, hs, r);
        float border = mode - 1.0f;
        if (border > 0.05f) {
            float ring = abs(d + border * 0.5f) - border * 0.5f;
            alpha *= (1.0f - smoothstep(-0.6f, 0.8f, ring));
        } else {
            alpha *= (1.0f - smoothstep(-0.6f, 0.8f, d));
        }
    } else if (mode < -0.5f) {
        // AA Capsule line segment A(p01.xy) -> B(p01.zw), half-width = radius
        float d = sd_segment(in.lpos, in.p01.xy, in.p01.zw) - in.rad_mode.x;
        alpha *= (1.0f - smoothstep(-0.75f, 0.85f, d));
    }

    if (alpha < 0.002f) discard_fragment();
    return float4(in.col.rgb, alpha);
}
)MSL";

SDL_GPUShader* compile_shader(
    SDL_GPUDevice* dev, const char* src, const char* entry,
    SDL_GPUShaderStage stage, Uint32 num_samplers, Uint32 num_uniforms)
{
    SDL_GPUShaderCreateInfo info{};
    info.code = reinterpret_cast<const Uint8*>(src);
    info.code_size = std::strlen(src);
    info.entrypoint = entry;
    info.format = SDL_GPU_SHADERFORMAT_MSL;
    info.stage = stage;
    info.num_samplers = num_samplers;
    info.num_uniform_buffers = num_uniforms;
    SDL_GPUShader* sh = SDL_CreateGPUShader(dev, &info);
    if (!sh) std::cerr << "Shader compile failed (" << entry << "): " << SDL_GetError() << "\n";
    return sh;
}

} // namespace

Canvas2D::~Canvas2D() { shutdown(); }

bool Canvas2D::init(SDL_Window* window) {
    device_ = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_MSL | SDL_GPU_SHADERFORMAT_SPIRV, false, nullptr);
    if (!device_) {
        std::cerr << "SDL_CreateGPUDevice failed: " << SDL_GetError() << "\n";
        return false;
    }
    if (!SDL_ClaimWindowForGPUDevice(device_, window)) {
        std::cerr << "SDL_ClaimWindowForGPUDevice failed: " << SDL_GetError() << "\n";
        return false;
    }
    swap_fmt_ = SDL_GetGPUSwapchainTextureFormat(device_, window);
    SDL_SetGPUSwapchainParameters(device_, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC);

    if (!font_.build(30)) {
        std::cerr << "Warning: FreeType font load failed\n";
    }

    SDL_GPUSamplerCreateInfo sci{};
    sci.min_filter = SDL_GPU_FILTER_LINEAR;
    sci.mag_filter = SDL_GPU_FILTER_LINEAR;
    sci.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
    sci.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sci.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sci.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler_ = SDL_CreateGPUSampler(device_, &sci);

    // Upload FontAtlas texture
    SDL_GPUTextureCreateInfo tci{};
    tci.type = SDL_GPU_TEXTURETYPE_2D;
    tci.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    tci.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    tci.width = static_cast<Uint32>(font_.width());
    tci.height = static_cast<Uint32>(font_.height());
    tci.layer_count_or_depth = 1;
    tci.num_levels = 1;
    font_tex_ = SDL_CreateGPUTexture(device_, &tci);

    Uint32 tex_bytes = static_cast<Uint32>(font_.rgba_pixels().size());
    SDL_GPUTransferBufferCreateInfo tbci{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, tex_bytes, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(device_, &tbci);
    if (tb && font_tex_) {
        if (void* mp = SDL_MapGPUTransferBuffer(device_, tb, false)) {
            std::memcpy(mp, font_.rgba_pixels().data(), tex_bytes);
            SDL_UnmapGPUTransferBuffer(device_, tb);
            SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device_);
            SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
            SDL_GPUTextureTransferInfo src{tb, 0, static_cast<Uint32>(font_.width()), static_cast<Uint32>(font_.height())};
            SDL_GPUTextureRegion dst{font_tex_, 0, 0, 0, 0, 0, static_cast<Uint32>(font_.width()), static_cast<Uint32>(font_.height()), 1};
            SDL_UploadToGPUTexture(cp, &src, &dst, false);
            SDL_EndGPUCopyPass(cp);
            SDL_SubmitGPUCommandBuffer(cmd);
        }
        SDL_ReleaseGPUTransferBuffer(device_, tb);
    }

    SDL_GPUShader* vs = compile_shader(device_, kCanvasShaderMSL, "canvas_vert", SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
    SDL_GPUShader* fs = compile_shader(device_, kCanvasShaderMSL, "canvas_frag", SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 0);
    if (!vs || !fs) return false;

    SDL_GPUVertexBufferDescription vb_desc{0, sizeof(CanvasVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    SDL_GPUVertexAttribute attrs[5] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(CanvasVertex, x)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(CanvasVertex, u)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(CanvasVertex, r)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(CanvasVertex, p0x)},
        {4, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(CanvasVertex, radius)}
    };

    SDL_GPUColorTargetBlendState blend{};
    blend.enable_blend = true;
    blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    blend.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
    blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

    SDL_GPUColorTargetDescription ctd{swap_fmt_, blend};
    SDL_GPUGraphicsPipelineCreateInfo pci{};
    pci.vertex_shader = vs;
    pci.fragment_shader = fs;
    pci.vertex_input_state = {&vb_desc, 1, attrs, 5};
    pci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pci.target_info.num_color_targets = 1;
    pci.target_info.color_target_descriptions = &ctd;
    pso_ = SDL_CreateGPUGraphicsPipeline(device_, &pci);

    SDL_ReleaseGPUShader(device_, vs);
    SDL_ReleaseGPUShader(device_, fs);
    return pso_ != nullptr;
}

void Canvas2D::shutdown() {
    if (!device_) return;
    SDL_WaitForGPUIdle(device_);
    if (vbuf_) SDL_ReleaseGPUBuffer(device_, vbuf_);
    if (font_tex_) SDL_ReleaseGPUTexture(device_, font_tex_);
    if (sampler_) SDL_ReleaseGPUSampler(device_, sampler_);
    if (pso_) SDL_ReleaseGPUGraphicsPipeline(device_, pso_);
    SDL_DestroyGPUDevice(device_);
    device_ = nullptr;
    vbuf_ = nullptr;
    font_tex_ = nullptr;
    sampler_ = nullptr;
    pso_ = nullptr;
}

void Canvas2D::begin_frame(float logical_w, float logical_h, float dpi_scale) {
    logical_w_ = logical_w;
    logical_h_ = logical_h;
    dpi_ = dpi_scale;
    screen_px_w_ = static_cast<std::uint32_t>(std::max(1.0f, std::round(logical_w * dpi_scale)));
    screen_px_h_ = static_cast<std::uint32_t>(std::max(1.0f, std::round(logical_h * dpi_scale)));
    verts_.clear();
    batches_.clear();
    clip_stack_.clear();
    batches_.push_back({0, 0, false, {0, 0, static_cast<int>(screen_px_w_), static_cast<int>(screen_px_h_)}});
}

void Canvas2D::ensure_batch_clip() {
    bool has = !clip_stack_.empty();
    SDL_Rect r = has ? clip_stack_.back() : SDL_Rect{0, 0, static_cast<int>(screen_px_w_), static_cast<int>(screen_px_h_)};
    if (batches_.empty()) {
        batches_.push_back({static_cast<std::uint32_t>(verts_.size()), 0, has, r});
        return;
    }
    const auto& bk = batches_.back();
    if (bk.has_clip == has && bk.clip_px.x == r.x && bk.clip_px.y == r.y && bk.clip_px.w == r.w && bk.clip_px.h == r.h) {
        return;
    }
    if (bk.vert_count == 0) {
        batches_.back().has_clip = has;
        batches_.back().clip_px = r;
    } else {
        batches_.push_back({static_cast<std::uint32_t>(verts_.size()), 0, has, r});
    }
}

void Canvas2D::push_clip(float x, float y, float w, float h) {
    int px = static_cast<int>(std::floor(x * dpi_));
    int py = static_cast<int>(std::floor(y * dpi_));
    int pw = static_cast<int>(std::ceil(w * dpi_));
    int ph = static_cast<int>(std::ceil(h * dpi_));
    SDL_Rect next{std::max(0, px), std::max(0, py), std::max(1, pw), std::max(1, ph)};
    if (!clip_stack_.empty()) {
        const SDL_Rect& cur = clip_stack_.back();
        int x0 = std::max(cur.x, next.x);
        int y0 = std::max(cur.y, next.y);
        int x1 = std::min(cur.x + cur.w, next.x + next.w);
        int y1 = std::min(cur.y + cur.h, next.y + next.h);
        next = {x0, y0, std::max(0, x1 - x0), std::max(0, y1 - y0)};
    }
    clip_stack_.push_back(next);
    ensure_batch_clip();
}

void Canvas2D::pop_clip() {
    if (!clip_stack_.empty()) clip_stack_.pop_back();
    ensure_batch_clip();
}

void Canvas2D::push_tri(const CanvasVertex& a, const CanvasVertex& b, const CanvasVertex& c) {
    verts_.push_back(a);
    verts_.push_back(b);
    verts_.push_back(c);
    batches_.back().vert_count += 3;
}

void Canvas2D::push_quad_raw(const CanvasVertex& v0, const CanvasVertex& v1, const CanvasVertex& v2, const CanvasVertex& v3) {
    push_tri(v0, v1, v2);
    push_tri(v0, v2, v3);
}

void Canvas2D::fill_rect(float x, float y, float w, float h, Color c, float radius) {
    float u = 2.0f / font_.width();
    float v = 2.0f / font_.height();
    float cx = x + 0.5f * w, cy = y + 0.5f * h;
    float hw = 0.5f * w, hh = 0.5f * h;
    float mode = (radius > 0.01f) ? 1.0f : 0.0f;
    CanvasVertex v0{x,     y,     u, v, c.r, c.g, c.b, c.a, cx, cy, hw, hh, radius, mode};
    CanvasVertex v1{x + w, y,     u, v, c.r, c.g, c.b, c.a, cx, cy, hw, hh, radius, mode};
    CanvasVertex v2{x + w, y + h, u, v, c.r, c.g, c.b, c.a, cx, cy, hw, hh, radius, mode};
    CanvasVertex v3{x,     y + h, u, v, c.r, c.g, c.b, c.a, cx, cy, hw, hh, radius, mode};
    push_quad_raw(v0, v1, v2, v3);
}

void Canvas2D::stroke_rect(float x, float y, float w, float h, Color c, float thick, float radius) {
    float u = 2.0f / font_.width();
    float v = 2.0f / font_.height();
    float pad = 1.5f;
    float cx = x + 0.5f * w, cy = y + 0.5f * h;
    float hw = 0.5f * w, hh = 0.5f * h;
    float mode = 1.0f + std::max(0.5f, thick);
    CanvasVertex v0{x - pad,     y - pad,     u, v, c.r, c.g, c.b, c.a, cx, cy, hw, hh, radius, mode};
    CanvasVertex v1{x + w + pad, y - pad,     u, v, c.r, c.g, c.b, c.a, cx, cy, hw, hh, radius, mode};
    CanvasVertex v2{x + w + pad, y + h + pad, u, v, c.r, c.g, c.b, c.a, cx, cy, hw, hh, radius, mode};
    CanvasVertex v3{x - pad,     y + h + pad, u, v, c.r, c.g, c.b, c.a, cx, cy, hw, hh, radius, mode};
    push_quad_raw(v0, v1, v2, v3);
}

void Canvas2D::line(float x0, float y0, float x1, float y1, Color c, float thick) {
    float half_w = std::max(0.45f, thick * 0.5f);
    float pad = half_w + 1.5f;
    float minx = std::min(x0, x1) - pad, maxx = std::max(x0, x1) + pad;
    float miny = std::min(y0, y1) - pad, maxy = std::max(y0, y1) + pad;
    float u = 2.0f / font_.width();
    float v = 2.0f / font_.height();
    CanvasVertex q0{minx, miny, u, v, c.r, c.g, c.b, c.a, x0, y0, x1, y1, half_w, -1.0f};
    CanvasVertex q1{maxx, miny, u, v, c.r, c.g, c.b, c.a, x0, y0, x1, y1, half_w, -1.0f};
    CanvasVertex q2{maxx, maxy, u, v, c.r, c.g, c.b, c.a, x0, y0, x1, y1, half_w, -1.0f};
    CanvasVertex q3{minx, maxy, u, v, c.r, c.g, c.b, c.a, x0, y0, x1, y1, half_w, -1.0f};
    push_quad_raw(q0, q1, q2, q3);
}

void Canvas2D::polyline(const Float2* pts, int count, Color c, float thick, bool closed) {
    if (!pts || count < 2) return;
    for (int i = 0; i + 1 < count; ++i) {
        line(pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, c, thick);
    }
    if (closed && count >= 3) {
        line(pts[count - 1].x, pts[count - 1].y, pts[0].x, pts[0].y, c, thick);
    }
}

void Canvas2D::fill_circle(float cx, float cy, float r, Color c, int segs) {
    fill_rect(cx - r - 1.5f, cy - r - 1.5f, 2.0f * (r + 1.5f), 2.0f * (r + 1.5f), c, r);
    (void)segs;
}

void Canvas2D::stroke_circle(float cx, float cy, float r, Color c, float thick, int segs) {
    stroke_rect(cx - r, cy - r, 2.0f * r, 2.0f * r, c, thick, r);
    (void)segs;
}

void Canvas2D::stroke_arc(float cx, float cy, float r, float deg0, float deg1, Color c, float thick, int segs) {
    constexpr float kDeg2Rad = 3.14159265f / 180.0f;
    float px = cx + r * std::cos(deg0 * kDeg2Rad);
    float py = cy + r * std::sin(deg0 * kDeg2Rad);
    for (int i = 1; i <= segs; ++i) {
        float t = static_cast<float>(i) / segs;
        float a = (deg0 + (deg1 - deg0) * t) * kDeg2Rad;
        float nx = cx + r * std::cos(a);
        float ny = cy + r * std::sin(a);
        line(px, py, nx, ny, c, thick);
        px = nx;
        py = ny;
    }
}

void Canvas2D::fill_capsule(float x0, float y0, float x1, float y1, float half_w, Color c) {
    line(x0, y0, x1, y1, c, half_w * 2.0f);
}

void Canvas2D::fill_poly(const Float2* pts, int count, Color c) {
    if (!pts || count < 3) return;
    float u = 2.0f / font_.width();
    float v = 2.0f / font_.height();
    CanvasVertex v0{pts[0].x, pts[0].y, u, v, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f};
    for (int i = 1; i + 1 < count; ++i) {
        CanvasVertex v1{pts[i].x, pts[i].y, u, v, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f};
        CanvasVertex v2{pts[i + 1].x, pts[i + 1].y, u, v, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f};
        push_tri(v0, v1, v2);
    }
}

void Canvas2D::fill_quad(Float2 p0, Float2 p1, Float2 p2, Float2 p3, Color c) {
    float u = 2.0f / font_.width();
    float v = 2.0f / font_.height();
    push_quad_raw(
        {p0.x, p0.y, u, v, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f},
        {p1.x, p1.y, u, v, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f},
        {p2.x, p2.y, u, v, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f},
        {p3.x, p3.y, u, v, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f}
    );
}

float Canvas2D::measure_text(const std::string& s, float pt) const {
    return font_.measure_width(s, pt / font_.base_pixel_height());
}

void Canvas2D::text(float x, float y, const std::string& s, float pt, Color c) {
    float sc = pt / font_.base_pixel_height();
    float pen_x = x;
    float base_y = y + pt * 0.82f;
    for (char ch : s) {
        const GlyphInfo& g = font_.glyph(ch);
        if (g.w > 0.0f && g.h > 0.0f) {
            float gx = pen_x + g.bearing_x * sc;
            float gy = base_y - g.bearing_y * sc;
            float gw = g.w * sc;
            float gh = g.h * sc;
            push_quad_raw(
                {gx,      gy,      g.u0, g.v0, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f},
                {gx + gw, gy,      g.u1, g.v0, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f},
                {gx + gw, gy + gh, g.u1, g.v1, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f},
                {gx,      gy + gh, g.u0, g.v1, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0.0f}
            );
        }
        pen_x += g.advance * sc;
    }
}

void Canvas2D::text_centered(float cx, float y, const std::string& s, float pt, Color c) {
    text(cx - 0.5f * measure_text(s, pt), y, s, pt, c);
}

void Canvas2D::text_right(float rx, float y, const std::string& s, float pt, Color c) {
    text(rx - measure_text(s, pt), y, s, pt, c);
}

void Canvas2D::end_frame_and_present(SDL_Window* window, const std::string& capture_png_path) {
    if (!device_ || verts_.empty()) return;

    std::uint32_t bytes = static_cast<std::uint32_t>(verts_.size() * sizeof(CanvasVertex));
    if (!vbuf_ || bytes > vcap_) {
        if (vbuf_) SDL_ReleaseGPUBuffer(device_, vbuf_);
        vcap_ = std::max(bytes, static_cast<std::uint32_t>(bytes * 1.5f));
        SDL_GPUBufferCreateInfo bci{SDL_GPU_BUFFERUSAGE_VERTEX, vcap_, 0};
        vbuf_ = SDL_CreateGPUBuffer(device_, &bci);
    }
    if (!vbuf_) return;

    SDL_GPUTransferBufferCreateInfo tbci{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, bytes, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(device_, &tbci);
    if (!tb) return;
    if (void* ptr = SDL_MapGPUTransferBuffer(device_, tb, false)) {
        std::memcpy(ptr, verts_.data(), bytes);
        SDL_UnmapGPUTransferBuffer(device_, tb);
    } else {
        SDL_ReleaseGPUTransferBuffer(device_, tb);
        return;
    }

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device_);
    if (!cmd) {
        SDL_ReleaseGPUTransferBuffer(device_, tb);
        return;
    }
    {
        SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation src{tb, 0};
        SDL_GPUBufferRegion dst{vbuf_, 0, bytes};
        SDL_UploadToGPUBuffer(cp, &src, &dst, true);
        SDL_EndGPUCopyPass(cp);
    }

    bool offscreen = !capture_png_path.empty();
    SDL_GPUTexture* target_tex = nullptr;
    SDL_GPUTexture* offscreen_tex = nullptr;
    Uint32 sw = screen_px_w_, sh = screen_px_h_;

    if (offscreen) {
        SDL_GPUTextureCreateInfo otci{};
        otci.type = SDL_GPU_TEXTURETYPE_2D;
        otci.format = swap_fmt_;
        otci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        otci.width = sw;
        otci.height = sh;
        otci.layer_count_or_depth = 1;
        otci.num_levels = 1;
        offscreen_tex = SDL_CreateGPUTexture(device_, &otci);
        target_tex = offscreen_tex;
    } else {
        SDL_GPUTexture* swap_tex = nullptr;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &swap_tex, &sw, &sh) || !swap_tex) {
            SDL_SubmitGPUCommandBuffer(cmd);
            SDL_ReleaseGPUTransferBuffer(device_, tb);
            return;
        }
        target_tex = swap_tex;
    }

    if (target_tex) {
        SDL_GPUColorTargetInfo cti{};
        cti.texture = target_tex;
        cti.clear_color = {0.039f, 0.043f, 0.051f, 1.0f};
        cti.load_op = SDL_GPU_LOADOP_CLEAR;
        cti.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &cti, 1, nullptr);
        SDL_GPUViewport vp{0.0f, 0.0f, static_cast<float>(sw), static_cast<float>(sh), 0.0f, 1.0f};
        SDL_SetGPUViewport(rp, &vp);
        SDL_BindGPUGraphicsPipeline(rp, pso_);

        struct { float w, h, p0, p1; } u{logical_w_, logical_h_, 0, 0};
        SDL_PushGPUVertexUniformData(cmd, 0, &u, sizeof(u));
        SDL_GPUTextureSamplerBinding tsb{font_tex_, sampler_};
        SDL_BindGPUFragmentSamplers(rp, 0, &tsb, 1);
        SDL_GPUBufferBinding vbb{vbuf_, 0};
        SDL_BindGPUVertexBuffers(rp, 0, &vbb, 1);

        for (const auto& b : batches_) {
            if (b.vert_count == 0) continue;
            if (b.has_clip) SDL_SetGPUScissor(rp, &b.clip_px);
            else {
                SDL_Rect full{0, 0, static_cast<int>(sw), static_cast<int>(sh)};
                SDL_SetGPUScissor(rp, &full);
            }
            SDL_DrawGPUPrimitives(rp, b.vert_count, 1, b.first_vert, 0);
        }
        SDL_EndGPURenderPass(rp);
    }

    if (offscreen && offscreen_tex) {
        Uint32 buf_bytes = sw * sh * 4;
        SDL_GPUTransferBufferCreateInfo dl_ci{SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, buf_bytes, 0};
        SDL_GPUTransferBuffer* dl = SDL_CreateGPUTransferBuffer(device_, &dl_ci);
        if (dl) {
            SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
            SDL_GPUTextureRegion src_reg{offscreen_tex, 0, 0, 0, 0, 0, sw, sh, 1};
            SDL_GPUTextureTransferInfo dst_info{dl, 0, sw, sh};
            SDL_DownloadFromGPUTexture(cp, &src_reg, &dst_info);
            SDL_EndGPUCopyPass(cp);

            SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
            SDL_WaitForGPUFences(device_, true, &fence, 1);
            SDL_ReleaseGPUFence(device_, fence);

            if (void* pixels = SDL_MapGPUTransferBuffer(device_, dl, false)) {
                SDL_PixelFormat pfmt = (swap_fmt_ == SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM)
                                     ? SDL_PIXELFORMAT_RGBA32 : SDL_PIXELFORMAT_BGRA32;
                if (SDL_Surface* surf = SDL_CreateSurfaceFrom(static_cast<int>(sw), static_cast<int>(sh), pfmt, pixels, static_cast<int>(sw * 4))) {
                    SDL_SavePNG(surf, capture_png_path.c_str());
                    SDL_DestroySurface(surf);
                }
                SDL_UnmapGPUTransferBuffer(device_, dl);
            }
            SDL_ReleaseGPUTransferBuffer(device_, dl);
        } else {
            SDL_SubmitGPUCommandBuffer(cmd);
        }
        SDL_ReleaseGPUTexture(device_, offscreen_tex);
    } else {
        SDL_SubmitGPUCommandBuffer(cmd);
    }
    SDL_ReleaseGPUTransferBuffer(device_, tb);
}

} // namespace mf
