// Ported from linuxdoom-1.10/p_maputl.c and m_bbox.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "math/Fixed.h"
#include "play/Map.h"

namespace doom::play {

// A rectangle of the map. The things are squares for the walls: they do not turn.
struct Box {
    math::Fixed left;
    math::Fixed right;
    math::Fixed bottom;
    math::Fixed top;

    // The place that a thing takes.
    static Box around(math::Fixed x, math::Fixed y, math::Fixed radius) {
        return {.left = x - radius, .right = x + radius, .bottom = y - radius, .top = y + radius};
    }
};

// If a point is behind a line, as if it had no ends. Its front is at the right of who goes from its start to its end
// (P_PointOnLineSide).
bool isBehind(const Line& line, math::Fixed x, math::Fixed y);

// If a line goes through a box. To share an edge is not enough (P_BoxOnLineSide and the start of PIT_CheckLine).
bool crosses(const Line& line, const Box& box);

// How far (x, y) is from (0, 0), more or less: up to a 12 % too far, but without a square root (P_AproxDistance).
math::Fixed approximateDistance(math::Fixed x, math::Fixed y);

// The hole that a line with two sides leaves (P_LineOpening).
struct Opening {
    math::Fixed bottom; // the highest floor
    math::Fixed top;    // the lowest ceiling
    math::Fixed lowFloor;
};

// The line needs its two sides.
Opening openingOf(const Line& line);

} // namespace doom::play
