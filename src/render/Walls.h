// Ported from linuxdoom-1.10/r_bsp.c and r_segs.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <optional>

#include "play/Map.h"
#include "render/ColumnClipper.h"
#include "render/Textures.h"
#include "render/View.h"
#include "video/Screen.h"

namespace doom::render {
// The rows of a column where something can still be drawn, both ends included. There are none if `first` is below
// `last`
struct RowRange {
    int first = 0;
    int last = View::kHeight - 1;
};

// Draws one picture of the map. For now all its walls have the same light, and floors, ceilings and the sky have plain
// colors.
class Walls {
public:
    Walls(const View& view, const Textures& textures, video::Screen& screen)
        : view_(&view), textures_(&textures), screen_(&screen) {}

    void draw(const play::Map& map);

private:
    void addSeg(const play::Seg& seg, const play::Sector& front);
    void drawRange(const play::Seg& seg, const play::Sector& front, ColumnRange range);

    // The columns a seg takes, hidden or not. Empty if it is out of view or seen from behind.
    std::optional<ColumnRange> columnsOf(const play::Seg& seg) const;

    const View* view_;
    const Textures* textures_;
    video::Screen* screen_;
    ColumnClipper clipper_;
    // What the steps and upper walls leave free in each column (ceilingclip and floorclip, which hold the row before
    // and the row after)
    std::array<RowRange, View::kWidth> open_{};
};

} // namespace doom::render
