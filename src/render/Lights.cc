// Ported from linuxdoom-1.10/r_data.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Lights.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

#include "math/Fixed.h"
#include "render/View.h"
#include "wad/WadFile.h"

namespace doom::render {

namespace {

constexpr int kScaleShift = 12; // LIGHTSCALESHIFT: 16 steps for each unit of the scale

} // namespace

// R_InitColormaps
Lights::Lights(const wad::WadFile& wad) {
    const auto data = wad.data("COLORMAP");

    if (data.size() < ColorMap::extent * kMapCount) {
        throw std::out_of_range("damaged COLORMAP");
    }

    colors_.resize(data.size());
    std::ranges::transform(data, colors_.begin(), [](std::byte color) { return std::to_integer<std::uint8_t>(color); });
}

// The original has the results of these two in tables, made in R_ExecuteSetViewSize and R_InitLightTables
ColorMap Lights::forWall(int light, math::Fixed scale) const {
    constexpr int kLargestStep = 47; // MAXLIGHTSCALE - 1: closer than this, it does not get lighter

    return forLight(light, std::min(scale.raw() >> kScaleShift, kLargestStep) / 2);
}

ColorMap Lights::forFloor(int light, math::Fixed distance) const {
    constexpr int kDistanceShift = 20;           // LIGHTZSHIFT: steps of 16 units
    constexpr std::uint32_t kFarthestStep = 127; // MAXLIGHTZ - 1
    // Without sign, so a distance that did not fit and is negative counts as very far
    const std::uint32_t step = std::min(static_cast<std::uint32_t>(distance.raw()) >> kDistanceShift, kFarthestStep);
    // The scale of a wall at that distance
    const math::Fixed end = math::Fixed::fromRaw(static_cast<std::int32_t>((step + 1) << kDistanceShift));

    return forLight(light, ((View::kProjection / end).raw() >> kScaleShift) / 2);
}

// Each light starts 4 maps darker than the next one
ColorMap Lights::forLight(int light, int closeness) const {
    constexpr int kBrightest = 15; // LIGHTLEVELS - 1
    const int farthest = (kBrightest - std::clamp(light, 0, kBrightest)) * 4;

    return map(std::clamp(farthest - closeness, 0, kMapCount - 1));
}

ColorMap Lights::map(int number) const {
    return std::span(colors_).subspan(static_cast<std::size_t>(number) * ColorMap::extent).first<ColorMap::extent>();
}

} // namespace doom::render
