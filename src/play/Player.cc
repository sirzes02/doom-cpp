// Ported from linuxdoom-1.10/p_user.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Player.h"

#include <algorithm>
#include <cstdint>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"
#include "play/InfoIds.h"
#include "play/Level.h"
#include "play/MapObject.h"
#include "play/Use.h"

namespace doom::play {

using math::Angle;
using math::Fixed;

namespace {

// Pushes a thing in a direction (P_Thrust)
void push(MapObject& object, Angle direction, Fixed strength) {
    object.momentumX = object.momentumX + (strength * math::cosine(direction));
    object.momentumY = object.momentumY + (strength * math::sine(direction));
}

// P_MovePlayer
void obey(const TicCommand& command, MapObject& object, bool isOnGround) {
    constexpr int kStrength = 2048;

    object.angle = object.angle + Angle::fromRaw(static_cast<std::uint32_t>(command.turn) << 16);

    // In the air it can turn, but not walk
    if (isOnGround) {
        push(object, object.angle, Fixed::fromRaw(command.forward * kStrength));
        push(object, object.angle - math::kAngle90, Fixed::fromRaw(command.side * kStrength));
    }

    // Its legs also move in the air
    if ((command.forward != 0 || command.side != 0) && object.state == StateId::Play) {
        setState(object, StateId::PlayRun1);
    }
}

// Goes back to the normal height, a bit faster in each tic
void recoverHeight(Player& player) {
    constexpr Fixed kLowest = Fixed::fromRaw(kViewHeight.raw() / 2);
    constexpr Fixed kAcceleration = Fixed::fromRaw(Fixed::fromInt(1).raw() / 4);
    constexpr Fixed kSmallest = Fixed::fromRaw(1); // not 0, which means that there is nothing to recover

    player.viewHeight = player.viewHeight + player.viewHeightChange;

    if (player.viewHeight > kViewHeight) {
        player.viewHeight = kViewHeight;
        player.viewHeightChange = Fixed{};
    }

    if (player.viewHeight < kLowest) {
        player.viewHeight = kLowest;
        player.viewHeightChange = std::max(player.viewHeightChange, kSmallest);
    }

    if (player.viewHeightChange != Fixed{}) {
        player.viewHeightChange = player.viewHeightChange + kAcceleration;

        if (player.viewHeightChange == Fixed{}) {
            player.viewHeightChange = kSmallest;
        }
    }
}

// Where the eyes are (P_CalcHeight)
void updateView(Player& player, int tic, bool isOnGround) {
    constexpr Fixed kLargestBob = Fixed::fromInt(16); // MAXBOB
    constexpr std::uint32_t kBobStep = 8192 / 20;     // it goes up and down every 20 tics
    constexpr Fixed kUnderCeiling = Fixed::fromInt(4);
    const MapObject& object = *player.object;

    // The square of its speed, divided by 4
    const Fixed square = (object.momentumX * object.momentumX) + (object.momentumY * object.momentumY);
    player.bob = std::min(Fixed::fromRaw(square.raw() >> 2), kLargestBob);

    // The original also wants to keep the eyes under the ceiling here, but then it forgets it
    if (!isOnGround) {
        player.viewZ = object.z + player.viewHeight;

        return;
    }

    const Angle phase = Angle::fromFine(kBobStep * static_cast<std::uint32_t>(tic));
    const Fixed shake = Fixed::fromRaw(player.bob.raw() / 2) * math::sine(phase);
    recoverHeight(player);
    player.viewZ = std::min(object.z + player.viewHeight + shake, object.ceilingZ - kUnderCeiling);
}

} // namespace

void think(Player& player, Level& level) {
    MapObject& object = *player.object;
    const bool isOnGround = object.z <= object.floorZ;

    obey(player.command, object, isOnGround);
    updateView(player, level.tic, isOnGround);

    if (player.command.use && !player.wasUsing) {
        use(level, object);
    }

    player.wasUsing = player.command.use;
}

} // namespace doom::play
