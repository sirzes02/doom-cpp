// Ported from linuxdoom-1.10/r_data.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Lights.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

#include "math/Fixed.h"
#include "wad/WadFile.h"

namespace doom::render {

// R_InitColormaps
Lights::Lights(const wad::WadFile& wad) {
    const auto data = wad.data("COLORMAP");

    if (data.size() < ColorMap::extent * kMapCount) {
        throw std::out_of_range("damaged COLORMAP");
    }

    colors_.resize(data.size());
    std::ranges::transform(data, colors_.begin(), [](std::byte color) { return std::to_integer<std::uint8_t>(color); });
}

// The original has the results in a table, made in R_ExecuteSetViewSize
ColorMap Lights::forWall(int light, math::Fixed scale) const {
    constexpr int kBrightest = 15;   // LIGHTLEVELS - 1
    constexpr int kScaleShift = 12;  // LIGHTSCALESHIFT: 16 steps for each unit of the scale
    constexpr int kLargestStep = 47; // MAXLIGHTSCALE - 1: closer than this, it does not get lighter

    // Each light starts 4 maps darker than the next one, and gets one lighter every 2 steps
    const int farthest = (kBrightest - std::clamp(light, 0, kBrightest)) * 4;
    const int step = std::min(scale.raw() >> kScaleShift, kLargestStep);
    const int map = std::clamp(farthest - (step / 2), 0, kMapCount - 1);

    return std::span(colors_).subspan(static_cast<std::size_t>(map) * ColorMap::extent).first<ColorMap::extent>();
}

} // namespace doom::render
