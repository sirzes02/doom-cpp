// Ported from linuxdoom-1.10/p_mobj.c and p_map.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Momentum.h"

#include <algorithm>

#include "math/Fixed.h"
#include "play/Info.h"
#include "play/InfoIds.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "play/Movement.h"
#include "play/Player.h"

namespace doom::play {

using math::Fixed;

namespace {

constexpr Fixed kFastest = Fixed::fromInt(30); // MAXMOVE
constexpr Fixed kGravity = Fixed::fromInt(1);

bool isBetween(Fixed value, Fixed limit) {
    return value > -limit && value < limit;
}

bool isWalking(const Player* player) {
    return player != nullptr && (player->command.forward != 0 || player->command.side != 0);
}

// The last thing that P_SlideMove tries: only to the north or the south, and if not, only to the east or the west. The
// rest of it, which follows the wall, will come with the lines that are crossed by a trace
void slide(Map& map, MapObject& object) {
    if (!tryMove(map, object, object.x, object.y + object.momentumY)) {
        tryMove(map, object, object.x + object.momentumX, object.y);
    }
}

// The last part of P_XYMovement
void slowDown(MapObject& object) {
    constexpr Fixed kStopped = Fixed::fromRaw(0x1000);  // STOPSPEED
    constexpr Fixed kFriction = Fixed::fromRaw(0xe800); // 0.90625
    constexpr Fixed kCorpseSpeed = Fixed::fromRaw(0x4001);

    // In the air nothing slows it down
    if (object.z > object.floorZ) {
        return;
    }

    // A dead body does not stop with a part of it out of a step: it goes on until it falls
    const bool isFast = !isBetween(object.momentumX, kCorpseSpeed) || !isBetween(object.momentumY, kCorpseSpeed);

    if ((object.flags & flags::kCorpse) != 0 && isFast && object.floorZ != object.sector->floorHeight) {
        return;
    }

    if (isBetween(object.momentumX, kStopped) && isBetween(object.momentumY, kStopped) && !isWalking(object.player)) {
        // The legs of the player stop too
        if (object.player != nullptr && object.state >= StateId::PlayRun1 && object.state <= StateId::PlayRun4) {
            setState(object, StateId::Play);
        }

        object.momentumX = Fixed{};
        object.momentumY = Fixed{};
    } else {
        object.momentumX = object.momentumX * kFriction;
        object.momentumY = object.momentumY * kFriction;
    }
}

} // namespace

void moveAcross(Map& map, MapObject& object) {
    constexpr Fixed kLongest = Fixed::fromRaw(kFastest.raw() / 2);

    object.momentumX = std::clamp(object.momentumX, -kFastest, kFastest);
    object.momentumY = std::clamp(object.momentumY, -kFastest, kFastest);
    Fixed leftX = object.momentumX;
    Fixed leftY = object.momentumY;

    while (leftX != Fixed{} || leftY != Fixed{}) {
        Fixed x = object.x + leftX;
        Fixed y = object.y + leftY;

        // A long move is done in halves, not to go through anything. The original forgets the ones to the west and to
        // the south, which are negative, and so do we: there the things that are very fast go through thin walls
        if (leftX > kLongest || leftY > kLongest) {
            x = object.x + Fixed::fromRaw(leftX.raw() / 2);
            y = object.y + Fixed::fromRaw(leftY.raw() / 2);
            leftX = Fixed::fromRaw(leftX.raw() >> 1);
            leftY = Fixed::fromRaw(leftY.raw() >> 1);
        } else {
            leftX = Fixed{};
            leftY = Fixed{};
        }

        if (tryMove(map, object, x, y)) {
            continue;
        }

        if (object.player != nullptr) {
            slide(map, object);
        } else {
            object.momentumX = Fixed{};
            object.momentumY = Fixed{};
        }
    }

    slowDown(object);
}

void moveUpOrDown(MapObject& object) {
    // A step up: its feet go up at once, but its eyes do it little by little
    if (object.player != nullptr && object.z < object.floorZ) {
        Player& player = *object.player;
        player.viewHeight = player.viewHeight - (object.floorZ - object.z);
        player.viewHeightChange = Fixed::fromRaw((kViewHeight - player.viewHeight).raw() >> 3);
    }

    object.z = object.z + object.momentumZ;

    if (object.z <= object.floorZ) {
        // A hard fall bends its knees. The original also complains with a sound
        if (object.player != nullptr && object.momentumZ < Fixed::fromInt(-8)) {
            object.player->viewHeightChange = Fixed::fromRaw(object.momentumZ.raw() >> 3);
        }

        object.momentumZ = std::max(object.momentumZ, Fixed{});
        object.z = object.floorZ;
    } else if ((object.flags & flags::kNoGravity) == 0) {
        // It starts to fall twice as fast
        object.momentumZ = object.momentumZ - (object.momentumZ == Fixed{} ? kGravity + kGravity : kGravity);
    }

    if (object.z + object.height > object.ceilingZ) {
        object.momentumZ = std::min(object.momentumZ, Fixed{});
        object.z = object.ceilingZ - object.height;
    }
}

} // namespace doom::play
