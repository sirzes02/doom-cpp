// Ported from linuxdoom-1.10/r_bsp.c and r_segs.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <optional>

#include "play/Map.h"
#include "play/MapObject.h"
#include "render/ColumnClipper.h"
#include "render/Graphics.h"
#include "render/Planes.h"
#include "render/Sprites.h"
#include "render/View.h"
#include "render/WallPieces.h"
#include "video/Screen.h"

namespace doom::render {

// Draws one picture of the map: its walls, then the floors, ceilings and sky that can be seen between them, and
// then the things and the walls with holes.
class Walls {
public:
    Walls(const View& view, const Graphics& graphics, video::Screen& screen)
        : view_(&view), graphics_(&graphics), screen_(&screen), planes_(view, graphics, screen),
          wallPieces_(graphics, screen), sprites_(view, graphics, screen) {}

    void draw(const play::Map& map, std::span<const play::MapObject> objects = {});

private:
    void addSeg(const play::Seg& seg, const play::Sector& front);
    void drawRange(const play::Seg& seg, const play::Sector& front, ColumnRange range);

    // The columns a seg takes, hidden or not. Empty if it is out of view or seen from behind.
    std::optional<ColumnRange> columnsOf(const play::Seg& seg) const;

    const View* view_;
    const Graphics* graphics_;
    video::Screen* screen_;
    ColumnClipper clipper_;
    // What the steps and upper walls leave free in each column (ceilingclip and floorclip, which hold the row before
    // and the row after)
    std::array<RowRange, View::kWidth> open_{};
    Planes planes_;
    // The planes of the sector that is being drawn
    std::size_t floorPlane_ = 0;
    std::size_t ceilingPlane_ = 0;
    WallPieces wallPieces_;
    Sprites sprites_;
};

} // namespace doom::render
