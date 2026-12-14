// Ported from linuxdoom-1.10/r_data.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "math/Fixed.h"
#include "wad/WadFile.h"

namespace doom::render {

// For each color of the palette, the one to draw in its place (lighttable_t).
using ColorMap = std::span<const std::uint8_t, 256>;

// The COLORMAP lump: the same colors with 32 lights, from 0, as they are, to 31, almost black. There are only 256
// colors on screen, so a darker one has to be looked for among them, and id Software did it beforehand.
class Lights {
public:
    // Throws std::runtime_error if the lump is missing, or std::out_of_range if it is too short.
    explicit Lights(const wad::WadFile& wad);

    // The colors of a wall (scalelight). `light` goes from 0, dark, to 15, and what is out of there is the nearest one.
    // `scale` is how large the wall is seen: the farther away, the darker.
    ColorMap forWall(int light, math::Fixed scale) const;

private:
    static constexpr int kMapCount = 32; // NUMCOLORMAPS

    std::vector<std::uint8_t> colors_;
};

} // namespace doom::render
