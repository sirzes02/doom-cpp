// Ported from linuxdoom-1.10/p_spec.h and p_doors.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "play/Level.h"
#include "play/Map.h"
#include "play/MapObject.h"

namespace doom::play {

// A door is a sector with its ceiling on its floor. It opens when the ceiling goes up.

// Opens the door that is behind a line, if the one who uses it has its key. If it was already moving, it turns back
// (EV_VerticalDoor). The doors that are opened from far away will come with the switches.
void useDoor(Level& level, Line& line, const MapObject& user);

// An open door that closes after 30 seconds (P_SpawnDoorCloseIn30).
void closeLater(Level& level, Sector& sector);

// A door that opens after 5 minutes (P_SpawnDoorRaiseIn5Mins).
void openLater(Level& level, Sector& sector);

} // namespace doom::play
