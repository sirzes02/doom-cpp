// Ported from linuxdoom-1.10/r_defs.h (drawseg_t) and r_segs.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <utility>
#include <vector>

#include "math/Fixed.h"
#include "render/ColumnClipper.h"
#include "render/Graphics.h"
#include "render/Planes.h"
#include "render/Textures.h"
#include "video/Screen.h"

namespace doom::render {

// A texture with holes in the middle of a line with two sides, such as a grating. It can only be drawn after what is
// behind, so this is what has to be remembered of it until then.
struct MaskedWall {
    const Texture* texture = nullptr;
    math::Fixed textureTop; // the height of its first row, from the camera
    int light = 0;
    ColumnRange range;
    math::Fixed scale; // at the first column
    math::Fixed step;  // what the scale grows in each column
    // For each column, which one of the texture it is (maskedtexturecol) and the rows that nearer walls left free
    // (sprtopclip and sprbottomclip)
    std::vector<int> columns;
    std::vector<RowRange> open;
};

// The walls with holes of a picture, from near to far.
class MaskedWalls {
public:
    MaskedWalls(const Graphics& graphics, video::Screen& screen) : graphics_(&graphics), screen_(&screen) {}

    void clear() { walls_.clear(); }
    void add(MaskedWall wall) { walls_.push_back(std::move(wall)); }

    // From far to near: each one over the ones behind (R_DrawMasked).
    void draw();

private:
    void drawWall(const MaskedWall& wall);

    const Graphics* graphics_;
    video::Screen* screen_;
    std::vector<MaskedWall> walls_;
};

} // namespace doom::render
