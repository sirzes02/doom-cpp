// Ported from linuxdoom-1.10/p_spec.h and p_doors.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>

#include "play/Level.h"
#include "play/Map.h"
#include "play/MapObject.h"

namespace doom::play {

// A door is a sector with its ceiling on its floor. It opens when the ceiling goes up.

// Opens the door that is behind a line, if the one who uses it has its key. If it was already moving, it turns back
// (EV_VerticalDoor).
void useDoor(Level& level, Line& line, const MapObject& user);

// An open door that closes after 30 seconds (P_SpawnDoorCloseIn30).
void closeLater(Level& level, Sector& sector);

// A door that opens after 5 minutes (P_SpawnDoorRaiseIn5Mins).
void openLater(Level& level, Sector& sector);

// What it does (vldoor_e)
enum class DoorKind : std::uint8_t {
    Raise,         // it opens, waits, and closes again
    Open,          // it opens, and stays like that
    Close,         // it closes, and stays like that
    CloseThenOpen, // it closes, and opens after 30 seconds
    Delayed,       // it opens after 5 minutes (raiseIn5Mins). Then it is as Raise
};

enum class DoorSpeed : std::uint8_t {
    Normal, // 2 units in each tic
    Fast,   // 8
};

// Moves the doors that have the tag of a line, if they are still. False if there was none (EV_DoDoor).
bool moveDoors(Level& level, const Line& line, DoorKind kind, DoorSpeed speed);

// The same for a line that needs a key: the doors open fast, and stay like that (EV_DoLockedDoor).
bool openLockedDoors(Level& level, const Line& line, const MapObject& user);

} // namespace doom::play
