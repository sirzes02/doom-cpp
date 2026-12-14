// Ported from linuxdoom-1.10/p_map.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "play/Level.h"
#include "play/MapObject.h"

namespace doom::play {

// Moves a thing that has hit a wall as far as it can go, and then along the wall (P_SlideMove). Its momentum turns to
// follow the wall.
void slide(Level& level, MapObject& object);

} // namespace doom::play
