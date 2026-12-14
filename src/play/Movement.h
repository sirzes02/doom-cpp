// Ported from linuxdoom-1.10/p_map.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <vector>

#include "math/Fixed.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapObject.h"

namespace doom::play {

// What a thing finds in a place. In the original they are global variables: tmfloorz, tmceilingz and tmdropoffz.
struct Spot {
    bool isFree = false;
    math::Fixed floor;               // the highest one that it touches
    math::Fixed ceiling;             // the lowest one
    math::Fixed lowFloor;            // the lowest floor, to know if there is a drop
    std::vector<Line*> specialLines; // the ones that it touches and do something (spechit)
};

// What there would be if a thing was at (x, y), without moving it (P_CheckPosition).
Spot checkSpot(const Map& map, const MapObject& object, math::Fixed x, math::Fixed y);

// Moves a thing if it fits there, and it does not have to go up or down too much. If not, it stays where it was and
// the result is false (P_TryMove). The lines that it crosses may do something.
bool tryMove(Level& level, MapObject& object, math::Fixed x, math::Fixed y);

} // namespace doom::play
