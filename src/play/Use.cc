// Ported from linuxdoom-1.10/p_map.c and p_switch.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Use.h"

#include "math/Fixed.h"
#include "math/Tables.h"
#include "play/Doors.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapGeometry.h"
#include "play/MapObject.h"
#include "play/Trace.h"

namespace doom::play {

using math::Fixed;

namespace {

// P_UseSpecialLine. The switches will also come here
void useLine(Level& level, Line& line, const MapObject& user) {
    switch (line.special) {
    case 1:
    case 26:
    case 27:
    case 28:
    case 31:
    case 32:
    case 33:
    case 34:
    case 117:
    case 118:
        useDoor(level, line, user);
        break;
    default:
        break;
    }
}

} // namespace

void use(Level& level, const MapObject& user) {
    constexpr Fixed kReach = Fixed::fromInt(64); // USERANGE
    const Fixed x = user.x + (kReach * math::cosine(user.angle));
    const Fixed y = user.y + (kReach * math::sine(user.angle));

    for (const LineHit& hit : linesOnPath(level.map.blockMap, user.x, user.y, x, y)) {
        Line& line = *hit.line;

        // Only the first line that does something, and only from its front
        if (line.special != 0) {
            if (!isBehind(line, user.x, user.y)) {
                useLine(level, line, user);
            }

            return;
        }

        // Not through a wall, or a closed door. The original also makes a sound
        if (line.back == nullptr) {
            return;
        }

        const Opening opening = openingOf(line);

        if (opening.top <= opening.bottom) {
            return;
        }
    }
}

} // namespace doom::play
