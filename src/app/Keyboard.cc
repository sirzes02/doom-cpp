// Ported from linuxdoom-1.10/g_game.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "app/Keyboard.h"

#include "app/Event.h"

namespace doom::app {

void Keyboard::handle(const Event& event) {
    if (event.type == EventType::KeyDown) {
        down_[event.key] = true;
    } else if (event.type == EventType::KeyUp) {
        down_[event.key] = false;
    }
}

} // namespace doom::app
