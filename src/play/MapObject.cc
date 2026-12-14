// Ported from linuxdoom-1.10/p_mobj.c and info.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/MapObject.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/Map.h"
#include "wad/MapFormat.h"

namespace doom::play {

namespace {

// How a kind of thing is seen at the start
struct Look {
    std::int16_t type = 0; // its number in the map
    std::string_view sprite;
    char frame = 'A';
    bool isBright = false;
};

// Only the things of E1M1. The rest will come in phase 6, with the whole tables of info.c
constexpr std::array kLooks = {
    Look{.type = 10, .sprite = "PLAY", .frame = 'W', .isBright = false},   // the remains of a player
    Look{.type = 12, .sprite = "PLAY", .frame = 'W', .isBright = false},   // the same
    Look{.type = 15, .sprite = "PLAY", .frame = 'N', .isBright = false},   // a dead player
    Look{.type = 24, .sprite = "POL5", .frame = 'A', .isBright = false},   // a pool of blood and bones
    Look{.type = 35, .sprite = "CBRA", .frame = 'A', .isBright = true},    // a candelabra
    Look{.type = 48, .sprite = "ELEC", .frame = 'A', .isBright = false},   // a tall technological pillar
    Look{.type = 2001, .sprite = "SHOT", .frame = 'A', .isBright = false}, // the shotgun
    Look{.type = 2007, .sprite = "CLIP", .frame = 'A', .isBright = false}, // bullets
    Look{.type = 2008, .sprite = "SHEL", .frame = 'A', .isBright = false}, // shells
    Look{.type = 2011, .sprite = "STIM", .frame = 'A', .isBright = false}, // a stimpack
    Look{.type = 2012, .sprite = "MEDI", .frame = 'A', .isBright = false}, // a medikit
    Look{.type = 2014, .sprite = "BON1", .frame = 'A', .isBright = false}, // a health potion
    Look{.type = 2015, .sprite = "BON2", .frame = 'A', .isBright = false}, // an armor helmet
    Look{.type = 2018, .sprite = "ARM1", .frame = 'A', .isBright = false}, // the green armor
    Look{.type = 2019, .sprite = "ARM2", .frame = 'A', .isBright = false}, // the blue armor
    Look{.type = 2028, .sprite = "COLU", .frame = 'A', .isBright = true},  // a lamp
    Look{.type = 2035, .sprite = "BAR1", .frame = 'A', .isBright = false}, // a barrel
    Look{.type = 2048, .sprite = "AMMO", .frame = 'A', .isBright = false}, // a box of bullets
    Look{.type = 2049, .sprite = "SBOX", .frame = 'A', .isBright = false}, // a box of shells
    Look{.type = 3001, .sprite = "TROO", .frame = 'A', .isBright = false}, // an imp
    Look{.type = 3004, .sprite = "POSS", .frame = 'A', .isBright = false}, // a former human
};

} // namespace

math::Angle angleOf(const wad::MapThing& thing) {
    return math::Angle::fromRaw(math::kAngle45.raw() * static_cast<std::uint32_t>(thing.angle / 45));
}

std::vector<MapObject> spawnObjects(const Map& map) {
    constexpr int kMediumSkill = 2;      // MTF_NORMAL
    constexpr int kOnlyMultiplayer = 16; // without a name in the original
    std::vector<MapObject> objects;

    for (const wad::MapThing& thing : map.things) {
        const auto* const look = std::ranges::find(kLooks, thing.type, &Look::type);

        if ((thing.options & kMediumSkill) == 0 || (thing.options & kOnlyMultiplayer) != 0 || look == kLooks.end()) {
            continue;
        }

        const auto x = math::Fixed::fromInt(thing.x);
        const auto y = math::Fixed::fromInt(thing.y);
        const Sector& sector = map.sectorAt(x, y);
        objects.push_back({.x = x,
                           .y = y,
                           .z = sector.floorHeight,
                           .angle = angleOf(thing),
                           .sprite = look->sprite,
                           .frame = look->frame - 'A',
                           .isBright = look->isBright,
                           .sector = &sector});
    }

    return objects;
}

} // namespace doom::play
