// Ported from linuxdoom-1.10/r_bsp.c and r_segs.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <optional>

#include "play/Map.h"
#include "render/ColumnClipper.h"
#include "video/Screen.h"

namespace doom::render {

// Draws one picture of the map. For now only its solid walls, in gray, with a plain floor and ceiling.
class Walls {
public:
    Walls(const View& view, video::Screen& screen) : view_(&view), screen_(&screen) {}

    void draw(const play::Map& map);

private:
    void addSeg(const play::Seg& seg, const play::Sector& front);
    void drawRange(const play::Seg& seg, const play::Sector& front, ColumnRange range);

    // The columns a seg takes, hidden or not. Empty if it is out of view or seen from behind.
    std::optional<ColumnRange> columnsOf(const play::Seg& seg) const;

    const View* view_;
    video::Screen* screen_;
    ColumnClipper clipper_;
};

} // namespace doom::render
