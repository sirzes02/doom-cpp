// Ported from linuxdoom-1.10/p_spec.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Specials.h"

#include <algorithm>
#include <cstdint>
#include <limits>

#include "math/Fixed.h"
#include "play/Doors.h"
#include "play/Level.h"
#include "play/Lights.h"
#include "play/Map.h"
#include "wad/MapFormat.h"

namespace doom::play {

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
}

} // namespace doom::play
