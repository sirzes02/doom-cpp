// Ported from linuxdoom-1.10/i_video.c and st_stuff.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace doom::video {

struct Color {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
};

// The 256 colors that can be on screen at the same time. A pixel is a position in this list.
using Palette = std::array<Color, 256>;

// One of the 14 palettes of the PLAYPAL lump: 0 is the normal one, 1 to 8 turn red with pain, 9 to 12 turn yellow when
// picking something up, and 13 is the green of the radiation suit. Throws std::out_of_range if it does not exist.
Palette readPalette(std::span<const std::byte> playpal, std::size_t index);

} // namespace doom::video
