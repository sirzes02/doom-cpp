// Ported from linuxdoom-1.10/d_player.h, d_ticcmd.h and p_user.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>

#include "math/Fixed.h"
#include "play/MapObject.h"

namespace doom::play {

// How high the eyes of the player are over its feet (VIEWHEIGHT).
inline constexpr math::Fixed kViewHeight = math::Fixed::fromInt(41);

// What the player wants to do in a tic (ticcmd_t). The recorded games are a list of these.
struct TicCommand {
    std::int8_t forward = 0; // negative to go back
    std::int8_t side = 0;    // to the right, or to the left if it is negative
    std::int16_t turn = 0;   // the high half of an angle, to the left
};

// What the player has and the other things do not (player_t). For now, only what is needed to walk.
struct Player {
    MapObject* object = nullptr; // its body (mo)
    TicCommand command;
    // How high its eyes are over its feet, and how much that changes in each tic. They go down when it goes up a step
    // or falls, and then they recover
    math::Fixed viewHeight = kViewHeight;
    math::Fixed viewHeightChange; // deltaviewheight
    math::Fixed bob;              // how much the walk shakes it, for the eyes and the weapon
    math::Fixed viewZ;            // the final height of the eyes in the map
};

// One tic of the player: it does what its command says. Then its body moves as any other thing (P_PlayerThink). `tic`
// is the one of the level.
void think(Player& player, int tic);

} // namespace doom::play
