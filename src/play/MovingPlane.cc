// Ported from linuxdoom-1.10/p_floor.c, p_map.c and p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/MovingPlane.h"

#include <ranges>

#include "math/BoundingBox.h"
#include "math/Fixed.h"
#include "play/BlockMap.h"
#include "play/Info.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "play/Movement.h"

namespace doom::play {

using math::Fixed;

namespace {

// Puts a thing again between its floor and its ceiling, which may have moved. False if it does not fit
// (P_ThingHeightClip)
bool fitHeight(const Map& map, MapObject& object) {
    const bool isOnFloor = object.z == object.floorZ;
    const Spot spot = checkSpot(map, object, object.x, object.y);
    object.floorZ = spot.floor;
    object.ceilingZ = spot.ceiling;

    if (isOnFloor) {
        object.z = object.floorZ;
    } else if (object.z + object.height > object.ceilingZ) {
        object.z = object.ceilingZ - object.height;
    }

    return object.ceilingZ - object.floorZ >= object.height;
}

// Does it with all the things that can touch a sector, which are in the blocks around its lines. False if something
// alive does not fit (P_ChangeSector). The dead bodies and the dropped weapons that are crushed will come with the
// damage
bool fitObjects(const Map& map, const Sector& sector) {
    constexpr Fixed kLargestRadius = Fixed::fromInt(32); // MAXRADIUS

    math::BoundingBox box;

    for (const Line* line : sector.lines) {
        box.add(line->start->x, line->start->y);
        box.add(line->end->x, line->end->y);
    }

    const BlockMap& blocks = map.blockMap;
    const int lastColumn = blocks.columnOf(box.right + kLargestRadius);
    const int lastRow = blocks.rowOf(box.top + kLargestRadius);
    bool fits = true;

    for (int column = blocks.columnOf(box.left - kLargestRadius); column <= lastColumn; ++column) {
        for (int row = blocks.rowOf(box.bottom - kLargestRadius); row <= lastRow; ++row) {
            for (MapObject* object : blocks.objectsAt(column, row) | std::views::reverse) {
                if (!fitHeight(map, *object) && (object->flags & flags::kShootable) != 0) {
                    fits = false;
                }
            }
        }
    }

    return fits;
}

} // namespace

PlaneMove raiseCeiling(Map& map, Sector& sector, Fixed speed, Fixed target) {
    const Fixed before = sector.ceilingHeight;
    const bool arrives = before + speed > target;
    sector.ceilingHeight = arrives ? target : before + speed;

    // The target can be lower than where it was, so also going up something may not fit
    if (!fitObjects(map, sector) && arrives) {
        sector.ceilingHeight = before;
        fitObjects(map, sector);
    }

    return arrives ? PlaneMove::Arrived : PlaneMove::Moving;
}

PlaneMove lowerCeiling(Map& map, Sector& sector, Fixed speed, Fixed target) {
    const Fixed before = sector.ceilingHeight;
    const bool arrives = before - speed < target;
    sector.ceilingHeight = arrives ? target : before - speed;

    if (fitObjects(map, sector)) {
        return arrives ? PlaneMove::Arrived : PlaneMove::Moving;
    }

    sector.ceilingHeight = before;
    fitObjects(map, sector);

    // In its last step the original says that it has arrived, although it has not
    return arrives ? PlaneMove::Arrived : PlaneMove::Blocked;
}

} // namespace doom::play
