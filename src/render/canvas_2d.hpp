#pragma once

#include "render/font_atlas.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <cstdint>
#include <string>
#include <vector>

namespace mf {

struct Float2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Color {
    float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
};

struct CanvasVertex {
    float x, y;
    float u, v;
    float r, g, b, a;
    float p0x, p0y;  // rect center OR segment A
    float p1x, p1y;  // rect half-size OR segment B
    float radius;    // corner radius OR line half-thickness
    float mode_val;  // 0=plain, 1=SDF rounded rect/border(mode_val=border_thick+100 or negative?), >0.5..
};

// Encodes primitive mode cleanly:
// - mode_val == 0.0f : plain textured/tinted triangle (rect/poly/glyph)
// - mode_val >  0.0f : SDF rounded rect border thickness = (mode_val - 1.0f); fill if <= 0.01f (i.e. mode_val==1.0f)
// - mode_val <  0.0f : AA capsule line segment A(p0) -> B(p1), half-width = radius

class Canvas2D {
public:
    ~Canvas2D();

    bool init(SDL_Window* window);
    void shutdown();

    void begin_frame(float logical_w, float logical_h, float dpi_scale);
    void push_clip(float x, float y, float w, float h);
    void pop_clip();

    void fill_rect(float x, float y, float w, float h, Color c, float radius = 0.0f);
    void stroke_rect(float x, float y, float w, float h, Color c, float thick = 1.0f, float radius = 0.0f);
    void line(float x0, float y0, float x1, float y1, Color c, float thick = 1.5f);
    void polyline(const Float2* pts, int count, Color c, float thick = 1.5f, bool closed = false);

    void fill_circle(float cx, float cy, float r, Color c, int segs = 28);
    void stroke_circle(float cx, float cy, float r, Color c, float thick = 1.5f, int segs = 40);
    void stroke_arc(float cx, float cy, float r, float deg0, float deg1, Color c, float thick = 2.0f, int segs = 36);
    void fill_capsule(float x0, float y0, float x1, float y1, float half_w, Color c);
    void fill_poly(const Float2* pts, int count, Color c);
    void fill_quad(Float2 p0, Float2 p1, Float2 p2, Float2 p3, Color c);

    float measure_text(const std::string& text, float pt) const;
    void text(float x, float y, const std::string& s, float pt, Color c);
    void text_centered(float cx, float y, const std::string& s, float pt, Color c);
    void text_right(float rx, float y, const std::string& s, float pt, Color c);

    void end_frame_and_present(SDL_Window* window, const std::string& capture_png_path = "");

    const FontAtlas& font() const { return font_; }

private:
    struct Batch {
        std::uint32_t first_vert = 0;
        std::uint32_t vert_count = 0;
        bool has_clip = false;
        SDL_Rect clip_px{0, 0, 0, 0};
    };

    void ensure_batch_clip();
    void push_tri(const CanvasVertex& a, const CanvasVertex& b, const CanvasVertex& c);
    void push_quad_raw(const CanvasVertex& v0, const CanvasVertex& v1, const CanvasVertex& v2, const CanvasVertex& v3);

    SDL_GPUDevice* device_ = nullptr;
    SDL_GPUTextureFormat swap_fmt_ = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
    SDL_GPUGraphicsPipeline* pso_ = nullptr;
    SDL_GPUTexture* font_tex_ = nullptr;
    SDL_GPUSampler* sampler_ = nullptr;
    SDL_GPUBuffer* vbuf_ = nullptr;
    std::uint32_t vcap_ = 0;

    FontAtlas font_;
    std::vector<CanvasVertex> verts_;
    std::vector<Batch> batches_;
    std::vector<SDL_Rect> clip_stack_;

    float logical_w_ = 1440.0f;
    float logical_h_ = 860.0f;
    float dpi_ = 1.0f;
    std::uint32_t screen_px_w_ = 1440;
    std::uint32_t screen_px_h_ = 860;
};

} // namespace mf
