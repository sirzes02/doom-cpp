// Ported from linuxdoom-1.10/p_map.c and p_switch.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "play/Level.h"
#include "play/MapObject.h"

namespace doom::play {

// Uses what is in front of the player: a door, a switch... (P_UseLines and P_UseSpecialLine). For now, only the doors.
void use(Level& level, const MapObject& user);

} // namespace doom::play
