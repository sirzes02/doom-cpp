// Ported from linuxdoom-1.10/p_spec.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Specials.h"

#include <algorithm>
#include <cstdint>
#include <limits>

#include "math/Fixed.h"
#include "play/Doors.h"
#include "play/InfoIds.h"
#include "play/Level.h"
#include "play/Lights.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "play/Switches.h"
#include "wad/MapFormat.h"

namespace doom::play {

namespace {

// If a line only works the first time that it is crossed
bool worksOnce(int special) {
    switch (special) {
    case 2:
    case 3:
    case 4:
    case 16:
    case 108:
    case 109:
    case 110:
        return true;
    default:
        return false;
    }
}

bool isShot(ObjectKind kind) {
    switch (kind) {
    case ObjectKind::Rocket:
    case ObjectKind::Plasma:
    case ObjectKind::Bfg:
    case ObjectKind::Troopshot:
    case ObjectKind::Headshot:
    case ObjectKind::Bruisershot:
        return true;
    default:
        return false;
    }
}

} // namespace

Sector* sectorAcross(const Line& line, const Sector& sector) {
    if ((line.flags & wad::MapLineDef::kTwoSided) == 0 || line.front == nullptr || line.back == nullptr) {
        return nullptr;
    }

    return line.front->sector == &sector ? line.back->sector : line.front->sector;
}

int lowestLightAround(const Sector& sector) {
    int lowest = sector.lightLevel;

    for (const Line* line : sector.lines) {
        if (const Sector* other = sectorAcross(*line, sector)) {
            lowest = std::min(lowest, other->lightLevel);
        }
    }

    return lowest;
}

math::Fixed lowestCeilingAround(const Sector& sector) {
    auto lowest = math::Fixed::fromRaw(std::numeric_limits<std::int32_t>::max());

    for (const Line* line : sector.lines) {
        if (const Sector* other = sectorAcross(*line, sector)) {
            lowest = std::min(lowest, other->ceilingHeight);
        }
    }

    return lowest;
}

void spawnSpecials(Level& level) {
    constexpr int kFastDark = 15; // FASTDARK
    constexpr int kSlowDark = 35; // SLOWDARK: one second
    constexpr int kScrollingWall = 48;

    for (Sector& sector : level.map.sectors) {
        switch (sector.special) {
        case 1:
            spawnFlash(level, sector);
            break;
        case 2:
            spawnStrobe(level, sector, kFastDark, StrobeStart::Random);
            break;
        case 3:
            spawnStrobe(level, sector, kSlowDark, StrobeStart::Random);
            break;
        case 4:
            spawnStrobe(level, sector, kFastDark, StrobeStart::Random);
            sector.special = 4; // its floor still has to hurt
            break;
        case 8:
            spawnGlow(level, sector);
            break;
        case 10:
            closeLater(level, sector);
            break;
        case 12:
            spawnStrobe(level, sector, kSlowDark, StrobeStart::Together);
            break;
        case 13:
            spawnStrobe(level, sector, kFastDark, StrobeStart::Together);
            break;
        case 14:
            openLater(level, sector);
            break;
        case 17:
            spawnFireFlicker(level, sector);
            break;
        default: // 9 is a secret. The rest act on the player who is in them
            break;
        }
    }

    for (const Line& line : level.map.lines) {
        if (line.special == kScrollingWall && line.front != nullptr) {
            level.scrollingSides.push_back(line.front);
        }
    }
}

void crossLine(Level& level, Line& line, const MapObject& object) {
    // The monsters only open these ones
    constexpr int kForMonsters = 4;

    if (object.player == nullptr && (line.special != kForMonsters || isShot(object.kind))) {
        return;
    }

    switch (line.special) {
    case 2:
    case 86:
        moveDoors(level, line, DoorKind::Open, DoorSpeed::Normal);
        break;
    case 3:
    case 75:
        moveDoors(level, line, DoorKind::Close, DoorSpeed::Normal);
        break;
    case 4:
    case 90:
        moveDoors(level, line, DoorKind::Raise, DoorSpeed::Normal);
        break;
    case 16:
    case 76:
        moveDoors(level, line, DoorKind::CloseThenOpen, DoorSpeed::Normal);
        break;
    case 105:
    case 108:
        moveDoors(level, line, DoorKind::Raise, DoorSpeed::Fast);
        break;
    case 106:
    case 109:
        moveDoors(level, line, DoorKind::Open, DoorSpeed::Fast);
        break;
    case 107:
    case 110:
        moveDoors(level, line, DoorKind::Close, DoorSpeed::Fast);
        break;
    default:
        break;
    }

    if (worksOnce(line.special)) {
        line.special = 0;
    }
}

void updateSpecials(Level& level) {
    // The original never stops adding and after 15 minutes the number overflows, which is not allowed in C++. Going
    // back this much is not seen: the width of a texture always fits in it a whole number of times
    constexpr math::Fixed kTurn = math::Fixed::fromInt(1024);

    for (Side* side : level.scrollingSides) {
        side->textureOffset = side->textureOffset + math::Fixed::fromInt(1);

        if (side->textureOffset >= kTurn) {
            side->textureOffset = side->textureOffset - kTurn;
        }
    }

    updateButtons(level);
}

} // namespace doom::play
