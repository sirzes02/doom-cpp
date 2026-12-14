// Ported from linuxdoom-1.10/p_mobj.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <string_view>
#include <vector>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/Map.h"
#include "wad/MapFormat.h"

namespace doom::play {

// A thing that is in the map: a monster, a barrel, a weapon to take... For now, only what is needed to see it.
struct MapObject {
    math::Fixed x;
    math::Fixed y;
    math::Fixed z; // its feet
    math::Angle angle;
    std::string_view sprite; // 4 letters
    int frame = 0;
    bool isBright = false; // it is seen with all the light, like a lamp (FF_FULLBRIGHT)
    const Sector* sector = nullptr;
};

// The direction a thing looks in. There are only 8: the degrees in between are lost.
math::Angle angleOf(const wad::MapThing& thing);

// The things that are in the map at the start, for one player and the medium skill (P_SpawnMapThing).
std::vector<MapObject> spawnObjects(const Map& map);

} // namespace doom::play
