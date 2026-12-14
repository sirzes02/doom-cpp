// Ported from linuxdoom-1.10/p_spec.h and p_lights.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>

#include "play/Level.h"
#include "play/Map.h"

namespace doom::play {

// The lights that change by themselves, between the light of their sector and the lowest one around it. Each function
// adds a thinker to the level, and the sector is no longer special.

// A broken lamp: it goes off for a moment, now and then (P_SpawnLightFlash).
void spawnFlash(Level& level, Sector& sector);

// If a strobe starts at any moment or with the others that are like it.
enum class StrobeStart : std::uint8_t { Random, Together };

// A short light every `darkTics` (P_SpawnStrobeFlash).
void spawnStrobe(Level& level, Sector& sector, int darkTics, StrobeStart start);

// Up and down, little by little (P_SpawnGlowingLight).
void spawnGlow(Level& level, Sector& sector);

// Like a fire (P_SpawnFireFlicker).
void spawnFireFlicker(Level& level, Sector& sector);

} // namespace doom::play
