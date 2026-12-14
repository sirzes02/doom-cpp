// Ported from linuxdoom-1.10/p_spec.h and p_spec.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "play/Level.h"
#include "play/Map.h"

namespace doom::play {

// The sector at the other side of a line, or null if there is none (getNextSector).
Sector* sectorAcross(const Line& line, const Sector& sector);

// The lowest light of a sector and the ones around it (P_FindMinSurroundingLight).
int lowestLightAround(const Sector& sector);

// Starts what the special sectors do from the beginning (P_SpawnSpecials). For now, only their lights.
void spawnSpecials(Level& level);

} // namespace doom::play
