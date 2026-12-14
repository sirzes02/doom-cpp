// Ported from linuxdoom-1.10/p_mobj.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Random.h"
#include "play/Info.h"
#include "play/InfoIds.h"
#include "play/Map.h"
#include "wad/MapFormat.h"

namespace doom::play {

struct Level;

struct Player;

// A thing that is in the map (mobj_t): a monster, a barrel, a weapon to take... For now, only what is needed to see it.
struct MapObject {
    math::Fixed x;
    math::Fixed y;
    math::Fixed z; // its feet
    math::Angle angle;
    // What is seen now, from its state
    std::string_view sprite;
    int frame = 0;
    bool isBright = false;
    Sector* sector = nullptr;

    ObjectKind kind = ObjectKind::Player;
    StateId state = StateId::Null;
    int tics = State::kForever; // how long it will still be in its state

    // What it takes up: a square of twice its radius
    math::Fixed radius;
    math::Fixed height;
    std::uint32_t flags = 0; // it starts with the ones of its kind (play/Info.h)
    // Between what it can be: with a foot on a step, its floor is not the one of its sector
    math::Fixed floorZ;
    math::Fixed ceilingZ;

    // How much it moves in each tic
    math::Fixed momentumX;
    math::Fixed momentumY;
    math::Fixed momentumZ;

    Player* player = nullptr; // null if it is not the body of the player
};

// The direction a thing looks in. There are only 8: the degrees in between are lost.
math::Angle angleOf(const wad::MapThing& thing);

// A new thing on the floor, or hanging from the ceiling if its kind does, in its first state (P_SpawnMobj).
MapObject spawn(ObjectKind kind, const Map& map, math::Fixed x, math::Fixed y, math::Random& random);

// The things that are in the map at the start, for one player and the medium skill (P_SpawnMapThing). Throws
// std::runtime_error if the map has an unknown one.
std::vector<MapObject> spawnObjects(const Map& map, math::Random& random);

// Moves a thing to another state, and on to the next ones while they last 0 tics. False if it has to disappear
// (P_SetMobjState).
bool setState(MapObject& object, StateId id);

// One tic of a thing: it moves and goes through its states. False if it has to disappear (P_MobjThinker).
bool update(Level& level, MapObject& object);

// Tells the sector and the block where a thing is that they have it, so that it can be seen and hit
// (P_SetThingPosition). It has to be at the same address until it is taken out.
void putInMap(Map& map, MapObject& object);

// The opposite. Before a thing moves, it has to be taken out of where it was (P_UnsetThingPosition).
void takeFromMap(Map& map, MapObject& object);

} // namespace doom::play
