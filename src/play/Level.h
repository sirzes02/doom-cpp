// Ported from linuxdoom-1.10/p_tick.c and p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <vector>

#include "math/Random.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "play/Thinker.h"

namespace doom::play {

// A map that is being played, with all that lives in it. In the original these are global variables.
struct Level {
    Map map;
    math::Random random; // the numbers of the simulation (P_Random)
    std::vector<MapObject> objects;
    Thinkers thinkers;
    std::vector<Side*> scrollingSides; // their textures move all the time (linespeciallist)
    int tic = 0;                       // how many have passed (leveltime)

    // Puts in the map its things and its special sectors (P_SetupLevel).
    explicit Level(Map loaded);

    // The thing that the player moves. Throws std::runtime_error if the map does not have it.
    MapObject& player();

    // One tic (P_Ticker).
    void update();
};

} // namespace doom::play
