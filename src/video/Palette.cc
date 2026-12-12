// Ported from linuxdoom-1.10/i_video.c and st_stuff.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "video/Palette.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace doom::video {

namespace {

// 256 colors of 3 bytes: red, green and blue
constexpr std::size_t kPaletteSize = 768;

} // namespace

Palette readPalette(std::span<const std::byte> playpal, std::size_t index) {
    if (index >= playpal.size() / kPaletteSize) {
        throw std::out_of_range("palette not found");
    }

    const auto data = playpal.subspan(index * kPaletteSize, kPaletteSize);

    Palette palette;

    for (std::size_t i = 0; i < palette.size(); ++i) {
        palette[i] = {
            .red = std::to_integer<std::uint8_t>(data[i * 3]),
            .green = std::to_integer<std::uint8_t>(data[(i * 3) + 1]),
            .blue = std::to_integer<std::uint8_t>(data[(i * 3) + 2]),
        };
    }

    return palette;
}

} // namespace doom::video
