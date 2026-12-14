// Ported from linuxdoom-1.10/p_mobj.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/MapObject.h"

#include <cstdint>
#include <format>
#include <stdexcept>
#include <vector>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Random.h"
#include "play/Info.h"
#include "play/InfoIds.h"
#include "play/Map.h"
#include "play/Momentum.h"
#include "wad/MapFormat.h"

namespace doom::play {

namespace {

// Places that are not a thing: where the players start, and where they start in a deathmatch
constexpr int kLastPlayerStart = 4;
constexpr int kDeathmatchStart = 11;

void enterState(MapObject& object, StateId id) {
    const State& state = stateOf(id);
    object.state = id;
    object.tics = state.tics;
    object.sprite = state.sprite;
    object.frame = state.frame;
    object.isBright = state.isBright;
}

// If a thing is there with one player and the medium skill
bool isInGame(const wad::MapThing& thing) {
    constexpr int kMediumSkill = 2;      // MTF_NORMAL
    constexpr int kOnlyMultiplayer = 16; // without a name in the original

    if (thing.type <= kLastPlayerStart) {
        return thing.type == wad::MapThing::kPlayer1Start;
    }

    return thing.type != kDeathmatchStart && (thing.options & kOnlyMultiplayer) == 0 &&
           (thing.options & kMediumSkill) != 0;
}

ObjectKind kindOfThing(const wad::MapThing& thing) {
    if (thing.type == wad::MapThing::kPlayer1Start) {
        return ObjectKind::Player;
    }

    if (const auto kind = kindOf(thing.type)) {
        return *kind;
    }

    throw std::runtime_error(std::format("unknown thing {} at ({}, {})", thing.type, thing.x, thing.y));
}

} // namespace

math::Angle angleOf(const wad::MapThing& thing) {
    return math::Angle::fromRaw(math::kAngle45.raw() * static_cast<std::uint32_t>(thing.angle / 45));
}

MapObject spawn(ObjectKind kind, const Map& map, math::Fixed x, math::Fixed y, math::Random& random) {
    const ObjectInfo& info = infoOf(kind);
    Sector& sector = map.sectorAt(x, y);
    const bool hangs = (info.flags & flags::kSpawnCeiling) != 0;

    // Which player a monster looks for first (lastlook). There is only one, but the number has to be taken: if not,
    // all the ones after it would change
    random.next();

    MapObject object;
    object.x = x;
    object.y = y;
    object.z = hangs ? sector.ceilingHeight - info.height : sector.floorHeight;
    object.sector = &sector;
    object.kind = kind;
    object.radius = info.radius;
    object.height = info.height;
    object.flags = info.flags;
    object.floorZ = sector.floorHeight;
    object.ceilingZ = sector.ceilingHeight;
    enterState(object, info.spawnState); // without its action: the map is not ready yet

    return object;
}

std::vector<MapObject> spawnObjects(const Map& map, math::Random& random) {
    std::vector<MapObject> objects;

    for (const wad::MapThing& thing : map.things) {
        if (!isInGame(thing)) {
            continue;
        }

        const auto x = math::Fixed::fromInt(thing.x);
        const auto y = math::Fixed::fromInt(thing.y);
        MapObject object = spawn(kindOfThing(thing), map, x, y, random);
        object.angle = angleOf(thing);

        // Each one starts at another moment of its animation, so that they do not all move at once
        if (object.tics > 0) {
            object.tics = 1 + (random.next() % object.tics);
        }

        objects.push_back(object);
    }

    return objects;
}

bool setState(MapObject& object, StateId id) {
    while (id != StateId::Null) {
        enterState(object, id);
        // Here the original calls the action of the state. They will come with the monsters and the weapons

        if (object.tics != 0) {
            return true;
        }

        id = stateOf(id).next;
    }

    return false;
}

bool update(Level& level, MapObject& object) {
    using math::Fixed;

    if (object.momentumX != Fixed{} || object.momentumY != Fixed{}) {
        moveAcross(level, object);
    }

    if (object.z != object.floorZ || object.momentumZ != Fixed{}) {
        moveUpOrDown(object);
    }

    if (object.tics == State::kForever) {
        return true;
    }

    --object.tics;

    return object.tics != 0 || setState(object, stateOf(object.state).next);
}

void putInMap(Map& map, MapObject& object) {
    object.sector = &map.sectorAt(object.x, object.y);

    // Some things cannot be seen, and others cannot be hit
    if ((object.flags & flags::kNoSector) == 0) {
        object.sector->objects.push_back(&object);
    }

    if ((object.flags & flags::kNoBlockMap) == 0) {
        map.blockMap.add(object);
    }
}

void takeFromMap(Map& map, MapObject& object) {
    if ((object.flags & flags::kNoSector) == 0) {
        std::erase(object.sector->objects, &object);
    }

    if ((object.flags & flags::kNoBlockMap) == 0) {
        map.blockMap.remove(object);
    }
}

} // namespace doom::play
