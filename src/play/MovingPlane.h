// Ported from linuxdoom-1.10/p_floor.c and p_map.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>

#include "math/Fixed.h"
#include "play/Map.h"

namespace doom::play {

// How a tic of a floor or a ceiling that moves ended (result_e).
enum class PlaneMove : std::uint8_t {
    Moving,
    Blocked, // something does not fit, so it has not moved
    Arrived,
};

// Moves a ceiling one tic towards a height, with the things that are under it (T_MovePlane). The floors, and the
// ceilings that crush, will come with the lifts.
PlaneMove raiseCeiling(Map& map, Sector& sector, math::Fixed speed, math::Fixed target);
PlaneMove lowerCeiling(Map& map, Sector& sector, math::Fixed speed, math::Fixed target);

} // namespace doom::play
