// Ported from linuxdoom-1.10/r_draw.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Draw.h"

#include <algorithm>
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

math::Fixed textureStep(math::Fixed scale) {
    return math::Fixed::fromRaw(static_cast<std::int32_t>(0xffffffffU / static_cast<std::uint32_t>(scale.raw())));
}

void drawMaskedColumn(video::Screen& screen, int x, int first, int last, const MaskedColumn& column) {
    constexpr int kFractionBits = math::Fixed::kFractionBits;
    constexpr std::int64_t kOne = math::Fixed::fromInt(1).raw();
    // Where the row 0 is on the screen (sprtopscreen)
    const std::int64_t top = (math::Fixed::fromInt(View::kCenterY) - (column.top * column.scale)).raw();
    const std::span<std::uint8_t> pixels = screen.pixels();

    for (const Post& post : column.posts) {
        const int size = static_cast<int>(post.pixels.size());
        const std::int64_t start = top + (std::int64_t{column.scale.raw()} * post.top);
        const std::int64_t end = start + (std::int64_t{column.scale.raw()} * size);
        const int firstRow = std::max(static_cast<int>((start + kOne - 1) >> kFractionBits), first);
        const int lastRow = std::min(static_cast<int>((end - 1) >> kFractionBits), last);

        for (int y = firstRow; y <= lastRow; ++y) {
            const std::int64_t position =
                column.top.raw() - (post.top * kOne) + (std::int64_t{y - View::kCenterY} * column.step.raw());
            // The step is rounded, so the first pixel can be just above the post, or the last one just below. The
            // original draws there what is next in memory: a loose pixel of any color. Here, the nearest one
            const int row = std::clamp(static_cast<int>(position >> kFractionBits), 0, size - 1);
            pixels[(static_cast<std::size_t>(y) * video::Screen::kWidth) + static_cast<std::size_t>(x)] =
                column.colors[post.pixels[static_cast<std::size_t>(row)]];
        }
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
