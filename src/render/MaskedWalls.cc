// Ported from linuxdoom-1.10/r_segs.c and r_things.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/MaskedWalls.h"

#include <cstddef>
#include <ranges>

#include "math/Fixed.h"
#include "render/Draw.h"
#include "render/Planes.h"

namespace doom::render {

void MaskedWalls::draw() {
    for (const MaskedWall& wall : walls_ | std::views::reverse) {
        drawWall(wall);
    }
}

// R_RenderMaskedSegRange
void MaskedWalls::drawWall(const MaskedWall& wall) {
    math::Fixed scale = wall.scale;

    for (std::size_t i = 0; i < wall.columns.size(); ++i) {
        const RowRange& open = wall.open[i];
        drawMaskedColumn(*screen_, wall.range.first + static_cast<int>(i), open.first, open.last,
                         {.posts = wall.texture->posts(wall.columns[i]),
                          .top = wall.textureTop,
                          .scale = scale,
                          .step = textureStep(scale),
                          .colors = graphics_->lights.forWall(wall.light, scale)});
        scale = scale + wall.step;
    }
}

} // namespace doom::render
