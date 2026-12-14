// Ported from linuxdoom-1.10/p_mobj.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "play/Level.h"
#include "play/MapObject.h"

namespace doom::play {

// Moves a thing as much as its momentum says, and slows it down if it is on the floor (P_XYMovement). The walls stop
// it, but the player slides along them.
void moveAcross(Level& level, MapObject& object);

// Makes a thing fall, and stops it at the floor and the ceiling (P_ZMovement).
void moveUpOrDown(MapObject& object);

} // namespace doom::play
