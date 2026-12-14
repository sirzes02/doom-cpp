// Ported from linuxdoom-1.10/r_draw.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Draw.h"

#include <cstddef>
#include <cstdint>
#include <span>

#include "math/Fixed.h"
#include "render/Textures.h"
#include "render/View.h"
#include "video/Screen.h"

namespace doom::render {

// Goes down the screen one pixel at a time, and down the texture 1 / scale each time. The numbers are unsigned because
// they can overflow: it does no harm, since only the remainder of 128 is used
void drawColumn(video::Screen& screen, int x, int first, int last, const TexturedColumn& column) {
    if (first > last) {
        return;
    }

    const std::uint32_t step = 0xffffffffU / static_cast<std::uint32_t>(column.scale.raw()); // dc_iscale
    const auto rowsFromCenter = static_cast<std::uint32_t>(first - View::kCenterY);
    std::uint32_t row = static_cast<std::uint32_t>(column.top.raw()) + (rowsFromCenter * step);

    const std::span<std::uint8_t> pixels = screen.pixels();
    std::size_t pixel = (static_cast<std::size_t>(first) * video::Screen::kWidth) + static_cast<std::size_t>(x);

    for (int y = first; y <= last; ++y) {
        pixels[pixel] = column.colors[column.pixels[(row >> math::Fixed::kFractionBits) % Texture::kRows]];
        pixel += video::Screen::kWidth;
        row += step;
    }
}

} // namespace doom::render
