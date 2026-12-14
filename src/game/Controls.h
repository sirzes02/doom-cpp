// Ported from linuxdoom-1.10/g_game.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "app/Keyboard.h"
#include "play/Player.h"

namespace doom::game {

// Turns the keys that are down into what the player wants to do.
class Controls {
public:
    // Once per tic (G_BuildTiccmd).
    play::TicCommand read(const app::Keyboard& keyboard);

private:
    int turnTics_ = 0; // how long it has been turning (turnheld)
};

} // namespace doom::game
