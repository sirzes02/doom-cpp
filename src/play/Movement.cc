// Ported from linuxdoom-1.10/p_map.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Movement.h"

#include <algorithm>
#include <cstdint>

#include "math/Fixed.h"
#include "play/Info.h"
#include "play/InfoIds.h"
#include "play/Map.h"
#include "play/MapGeometry.h"
#include "play/MapObject.h"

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
bool addLine(Spot& spot, const Line& line, const MapObject& object, const Box& box) {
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

    return true;
}

} // namespace

Spot checkSpot(const Map& map, const MapObject& object, Fixed x, Fixed y) {
    const Sector& sector = map.sectorAt(x, y);
    Spot spot{
        .isFree = true, .floor = sector.floorHeight, .ceiling = sector.ceilingHeight, .lowFloor = sector.floorHeight};

    if (hasAny(object, flags::kNoClip)) {
        return spot;
    }

    const Box box = Box::around(x, y, object.radius);
    const BlockMap& blocks = map.blockMap;

    // A line that is in several blocks is looked at again. The original marks it to avoid it (validcount), but the
    // result is the same
    for (int column = blocks.columnOf(box.left); column <= blocks.columnOf(box.right); ++column) {
        for (int row = blocks.rowOf(box.bottom); row <= blocks.rowOf(box.top); ++row) {
            for (const Line* line : blocks.linesAt(column, row)) {
                if (!addLine(spot, *line, object, box)) {
                    spot.isFree = false;

                    return spot;
                }
            }
        }
    }

    return spot;
}

bool tryMove(const Map& map, MapObject& object, Fixed x, Fixed y) {
    constexpr Fixed kHighestStep = Fixed::fromInt(24);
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

    object.x = x;
    object.y = y;
    object.floorZ = spot.floor;
    object.ceilingZ = spot.ceiling;
    object.sector = &map.sectorAt(x, y);
    // Here the original also looks at the special lines that were crossed. They will come with the doors and the lifts

    return true;
}

} // namespace doom::play
