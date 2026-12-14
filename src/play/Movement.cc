// Ported from linuxdoom-1.10/p_map.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Movement.h"

#include <algorithm>
#include <cstdint>
#include <ranges>

#include "math/Fixed.h"
#include "play/Info.h"
#include "play/InfoIds.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapGeometry.h"
#include "play/MapObject.h"
#include "play/Specials.h"

namespace doom::play {

using math::Fixed;

namespace {

bool hasAny(const MapObject& object, std::uint32_t flags) {
    return (object.flags & flags) != 0;
}

// If a line stops a thing, whatever its heights are
bool isWall(const Line& line, const MapObject& object) {
    if (line.back == nullptr) {
        return true;
    }

    if (hasAny(object, flags::kMissile)) {
        return false;
    }

    return (line.flags & Line::kBlocks) != 0 ||
           (object.kind != ObjectKind::Player && (line.flags & Line::kBlocksMonsters) != 0);
}

// Adds to a place what a line has. False if it cannot be crossed (PIT_CheckLine)
bool addLine(Spot& spot, Line& line, const MapObject& object, const Box& box) {
    if (!crosses(line, box)) {
        return true;
    }

    if (isWall(line, object)) {
        return false;
    }

    const Opening opening = openingOf(line);
    spot.floor = std::max(spot.floor, opening.bottom);
    spot.ceiling = std::min(spot.ceiling, opening.top);
    spot.lowFloor = std::min(spot.lowFloor, opening.lowFloor);

    // It may be in several blocks
    if (line.special != 0 && std::ranges::find(spot.specialLines, &line) == spot.specialLines.end()) {
        spot.specialLines.push_back(&line);
    }

    return true;
}

// If two things cannot be in the same place. Their height does not matter: nothing can go over another
// (PIT_CheckThing). What is shot and what can be taken will come with the weapons and the items
bool collides(const MapObject& object, const MapObject& other, Fixed x, Fixed y) {
    const Fixed distance = object.radius + other.radius;

    return hasAny(other, flags::kSolid) && &other != &object && absolute(other.x - x) < distance &&
           absolute(other.y - y) < distance;
}

// If all the blocks that a box touches pass a check. It stops at the first one that does not
template <typename Check> bool allBlocks(const BlockMap& blocks, const Box& box, Check check) {
    for (int column = blocks.columnOf(box.left); column <= blocks.columnOf(box.right); ++column) {
        for (int row = blocks.rowOf(box.bottom); row <= blocks.rowOf(box.top); ++row) {
            if (!check(column, row)) {
                return false;
            }
        }
    }

    return true;
}

} // namespace

Spot checkSpot(const Map& map, const MapObject& object, Fixed x, Fixed y) {
    const Sector& sector = map.sectorAt(x, y);
    Spot spot{.isFree = true,
              .floor = sector.floorHeight,
              .ceiling = sector.ceilingHeight,
              .lowFloor = sector.floorHeight,
              .specialLines = {}};

    if (hasAny(object, flags::kNoClip)) {
        return spot;
    }

    // A thing is only in the block of its center, but it can go out of it. So the blocks around are also looked at, as
    // far as a radius of 32. Some monsters are wider, and then they may not stop what is near them, like in the
    // original
    constexpr Fixed kLargestRadius = Fixed::fromInt(32); // MAXRADIUS
    const BlockMap& blocks = map.blockMap;
    const Box box = Box::around(x, y, object.radius);
    const Box wideBox = Box::around(x, y, object.radius + kLargestRadius);

    const auto hasNoObject = [&](int column, int row) {
        return std::ranges::none_of(blocks.objectsAt(column, row),
                                    [&](const MapObject* other) { return collides(object, *other, x, y); });
    };
    // A line that is in several blocks is looked at again. The original marks it to avoid it (validcount), but the
    // result is the same
    const auto addLines = [&](int column, int row) {
        return std::ranges::all_of(blocks.linesAt(column, row),
                                   [&](Line* line) { return addLine(spot, *line, object, box); });
    };

    spot.isFree = allBlocks(blocks, wideBox, hasNoObject) && allBlocks(blocks, box, addLines);

    return spot;
}

bool tryMove(Level& level, MapObject& object, Fixed x, Fixed y) {
    constexpr Fixed kHighestStep = Fixed::fromInt(24);
    Map& map = level.map;
    const Spot spot = checkSpot(map, object, x, y);

    if (!spot.isFree) {
        return false;
    }

    if (!hasAny(object, flags::kNoClip)) {
        const bool fits = spot.ceiling - spot.floor >= object.height;
        const bool hitsCeiling = spot.ceiling - object.z < object.height;
        const bool isTooHigh = spot.floor - object.z > kHighestStep;
        const bool isDrop = spot.floor - spot.lowFloor > kHighestStep;

        if (!fits || (!hasAny(object, flags::kTeleport) && (hitsCeiling || isTooHigh)) ||
            (!hasAny(object, flags::kDropOff | flags::kFloat) && isDrop)) {
            return false;
        }
    }

    const Fixed oldX = object.x;
    const Fixed oldY = object.y;
    takeFromMap(map, object);
    object.x = x;
    object.y = y;
    object.floorZ = spot.floor;
    object.ceilingZ = spot.ceiling;
    putInMap(map, object);

    // To touch a line is not enough: its center has to go to the other side. The last one is the first, like in the
    // original
    if (!hasAny(object, flags::kTeleport | flags::kNoClip)) {
        for (Line* line : spot.specialLines | std::views::reverse) {
            if (isBehind(*line, object.x, object.y) != isBehind(*line, oldX, oldY)) {
                crossLine(level, *line, object);
            }
        }
    }

    return true;
}

} // namespace doom::play
