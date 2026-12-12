#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mf {

struct GlyphInfo {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    float w = 0, h = 0;
    float bearing_x = 0, bearing_y = 0;
    float advance = 0;
};

class FontAtlas {
public:
    bool build(int pixel_height = 28);

    int width() const { return width_; }
    int height() const { return height_; }
    float base_pixel_height() const { return static_cast<float>(base_px_); }
    const std::vector<std::uint8_t>& rgba_pixels() const { return rgba_; }

    const GlyphInfo& glyph(char c) const {
        unsigned char uc = static_cast<unsigned char>(c);
        if (uc < 32 || uc >= 128) uc = ' ';
        return glyphs_[uc - 32];
    }

    float measure_width(const std::string& text, float scale) const;

private:
    int width_ = 512;
    int height_ = 512;
    int base_px_ = 28;
    std::vector<std::uint8_t> rgba_;
    std::array<GlyphInfo, 96> glyphs_{};
};

} // namespace mf
