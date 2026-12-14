// Ported from linuxdoom-1.10/p_map.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Slide.h"

#include <array>
#include <optional>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapGeometry.h"
#include "play/MapObject.h"
#include "play/Movement.h"
#include "play/Trace.h"

namespace doom::play {

using math::Angle;
using math::Fixed;

namespace {

// If a thing cannot cross a line (PTR_SlideTraverse)
bool blocks(const Line& line, const MapObject& object) {
    constexpr Fixed kHighestStep = Fixed::fromInt(24);

    // A wall is only hit from its front
    if ((line.flags & Line::kTwoSided) == 0) {
        return !isBehind(line, object.x, object.y);
    }

    if (line.back == nullptr) {
        return true;
    }

    const Opening opening = openingOf(line);

    return opening.top - opening.bottom < object.height || opening.top - object.z < object.height ||
           opening.bottom - object.z > kHighestStep;
}

// The first wall that the thing finds, looking from the three corners that go ahead
std::optional<LineHit> nearestWall(const BlockMap& blockMap, const MapObject& object) {
    struct Corner {
        Fixed x;
        Fixed y;
    };

    const Fixed frontX = object.momentumX > Fixed{} ? object.radius : -object.radius;
    const Fixed frontY = object.momentumY > Fixed{} ? object.radius : -object.radius;
    const std::array<Corner, 3> corners = {
        {{.x = frontX, .y = frontY}, {.x = -frontX, .y = frontY}, {.x = frontX, .y = -frontY}}};
    std::optional<LineHit> nearest;

    for (const Corner& corner : corners) {
        const Fixed x = object.x + corner.x;
        const Fixed y = object.y + corner.y;

        for (const LineHit& hit : linesOnPath(blockMap, x, y, x + object.momentumX, y + object.momentumY)) {
            if (blocks(*hit.line, object)) {
                if (!nearest || hit.fraction < nearest->fraction) {
                    nearest = hit;
                }

                break;
            }
        }
    }

    return nearest;
}

// Keeps a part of the momentum, and of it only what goes along the wall (P_HitSlideLine)
void followWall(MapObject& object, const Line& line, Fixed part) {
    const Fixed lineX = line.end->x - line.start->x;
    const Fixed lineY = line.end->y - line.start->y;
    const Fixed x = object.momentumX * part;
    const Fixed y = object.momentumY * part;

    if (lineX == Fixed{} || lineY == Fixed{}) {
        object.momentumX = lineX == Fixed{} ? Fixed{} : x;
        object.momentumY = lineX == Fixed{} ? y : Fixed{};

        return;
    }

    Angle wall = math::directionOf(lineX, lineY);

    if (isBehind(line, object.x, object.y)) {
        wall = wall + math::kAngle180;
    }

    Angle difference = math::directionOf(x, y) - wall;

    if (difference > math::kAngle180) {
        difference = difference + math::kAngle180;
    }

    const Fixed speed = approximateDistance(x, y) * math::cosine(difference);
    object.momentumX = speed * math::cosine(wall);
    object.momentumY = speed * math::sine(wall);
}

} // namespace

void slide(Level& level, MapObject& object) {
    constexpr int kTries = 2; // with more it could turn forever in a corner
    constexpr Fixed kOne = Fixed::fromInt(1);
    constexpr Fixed kMargin = Fixed::fromRaw(0x800); // not to touch the wall

    for (int i = 0; i < kTries; ++i) {
        const auto wall = nearestWall(level.map.blockMap, object);

        if (!wall) {
            break; // it has hit a thing, or something between its corners
        }

        // Up to the wall
        const Fixed part = wall->fraction - kMargin;

        if (part > Fixed{} &&
            !tryMove(level, object, object.x + (object.momentumX * part), object.y + (object.momentumY * part))) {
            break;
        }

        if (wall->fraction == kOne) {
            return;
        }

        // And the rest, along it
        followWall(object, *wall->line, kOne - wall->fraction);

        if (tryMove(level, object, object.x + object.momentumX, object.y + object.momentumY)) {
            return;
        }
    }

    // The last chance: only to the north or the south, and if not, only to the east or the west
    if (!tryMove(level, object, object.x, object.y + object.momentumY)) {
        tryMove(level, object, object.x + object.momentumX, object.y);
    }
}

} // namespace doom::play
