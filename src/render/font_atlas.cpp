#include "render/font_atlas.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <filesystem>

namespace mf {

bool FontAtlas::build(int pixel_height) {
    base_px_ = pixel_height;
    width_ = 512;
    height_ = 512;
    rgba_.assign(static_cast<std::size_t>(width_) * height_ * 4, 0);

    // 4x4 opaque white block at top-left for untextured vector geometry
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            std::size_t p = (static_cast<std::size_t>(y) * width_ + x) * 4;
            rgba_[p + 0] = rgba_[p + 1] = rgba_[p + 2] = rgba_[p + 3] = 255;
        }
    }

    FT_Library ft = nullptr;
    if (FT_Init_FreeType(&ft) != 0) return false;

    const char* candidates[] = {
        "/System/Library/Fonts/SFNSMono.ttf",
        "/System/Library/Fonts/Menlo.ttc",
        "/System/Library/Fonts/Monaco.ttf",
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/HelveticaNeue.ttc",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "C:\\Windows\\Fonts\\consola.ttf"
    };

    FT_Face face = nullptr;
    for (const char* path : candidates) {
        if (std::filesystem::exists(path)) {
            if (FT_New_Face(ft, path, 0, &face) == 0) break;
        }
    }
    if (!face) {
        FT_Done_FreeType(ft);
        return false;
    }

    FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(pixel_height));

    int pen_x = 8;
    int pen_y = 6;
    int row_h = 0;

    for (int ch = 32; ch < 128; ++ch) {
        if (FT_Load_Char(face, static_cast<FT_ULong>(ch), FT_LOAD_RENDER) != 0) continue;
        FT_GlyphSlot g = face->glyph;
        int gw = static_cast<int>(g->bitmap.width);
        int gh = static_cast<int>(g->bitmap.rows);

        if (pen_x + gw + 2 >= width_) {
            pen_x = 4;
            pen_y += row_h + 4;
            row_h = 0;
        }
        if (pen_y + gh + 2 >= height_) break;

        for (int row = 0; row < gh; ++row) {
            for (int col = 0; col < gw; ++col) {
                std::uint8_t a = g->bitmap.buffer[row * g->bitmap.pitch + col];
                std::size_t dst = (static_cast<std::size_t>(pen_y + row) * width_ + (pen_x + col)) * 4;
                rgba_[dst + 0] = 255;
                rgba_[dst + 1] = 255;
                rgba_[dst + 2] = 255;
                rgba_[dst + 3] = a;
            }
        }

        GlyphInfo& info = glyphs_[ch - 32];
        info.u0 = static_cast<float>(pen_x) / width_;
        info.v0 = static_cast<float>(pen_y) / height_;
        info.u1 = static_cast<float>(pen_x + gw) / width_;
        info.v1 = static_cast<float>(pen_y + gh) / height_;
        info.w = static_cast<float>(gw);
        info.h = static_cast<float>(gh);
        info.bearing_x = static_cast<float>(g->bitmap_left);
        info.bearing_y = static_cast<float>(g->bitmap_top);
        info.advance = static_cast<float>(g->advance.x >> 6);

        pen_x += gw + 4;
        row_h = std::max(row_h, gh);
    }

    FT_Done_Face(face);
    FT_Done_FreeType(ft);
    return true;
}

float FontAtlas::measure_width(const std::string& text, float scale) const {
    float w = 0.0f;
    for (char c : text) w += glyph(c).advance * scale;
    return w;
}

} // namespace mf
