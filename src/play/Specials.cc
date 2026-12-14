// Ported from linuxdoom-1.10/p_spec.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Specials.h"

#include <algorithm>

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

void spawnSpecials(Level& level) {
    constexpr int kFastDark = 15; // FASTDARK
    constexpr int kSlowDark = 35; // SLOWDARK: one second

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
        case 12:
            spawnStrobe(level, sector, kSlowDark, StrobeStart::Together);
            break;
        case 13:
            spawnStrobe(level, sector, kFastDark, StrobeStart::Together);
            break;
        case 17:
            spawnFireFlicker(level, sector);
            break;
        default: // 9 is a secret, 10 and 14 are doors. The rest act on the player who is in them
            break;
        }
    }
}

} // namespace doom::play
