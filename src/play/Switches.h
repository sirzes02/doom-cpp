// Ported from linuxdoom-1.10/p_spec.h and p_switch.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "play/Level.h"
#include "play/Map.h"
#include "play/MapObject.h"

namespace doom::play {

// Does what a line does when it is used: a door that is there, or a switch that moves something far away
// (P_UseSpecialLine). For now, only the doors.
void useLine(Level& level, Line& line, const MapObject& user);

// One tic of the switches that are pressed: after a second they go back to how they were (P_UpdateSpecials).
void updateButtons(Level& level);

} // namespace doom::play
