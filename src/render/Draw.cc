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

// The positions in the texture are unsigned because they can overflow: it does no harm, since only the remainder of 128
// is used
void drawColumn(video::Screen& screen, int x, int first, int last, const TexturedColumn& column) {
    if (first > last) {
        return;
    }

    const auto step = static_cast<std::uint32_t>(column.step.raw());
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

void drawSpan(video::Screen& screen, int y, int first, int last, const TexturedSpan& span) {
    constexpr std::uint32_t kSize = 64;
    std::uint32_t flatX = span.x;
    std::uint32_t flatY = span.y;

    const std::span<std::uint8_t> pixels = screen.pixels();
    const std::size_t row = static_cast<std::size_t>(y) * video::Screen::kWidth;

    for (int x = first; x <= last; ++x) {
        const std::uint32_t column = (flatX >> math::Fixed::kFractionBits) % kSize;
        const std::uint32_t line = (flatY >> math::Fixed::kFractionBits) % kSize;
        pixels[row + static_cast<std::size_t>(x)] = span.colors[span.pixels[(line * kSize) + column]];
        flatX += static_cast<std::uint32_t>(span.stepX.raw());
        flatY += static_cast<std::uint32_t>(span.stepY.raw());
    }
}

} // namespace doom::render
