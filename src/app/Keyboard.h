// Ported from linuxdoom-1.10/g_game.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>

#include "app/Event.h"

namespace doom::app {

// Remembers which keys are being held down (gamekeydown).
class Keyboard {
public:
    void handle(const Event& event);

    bool isDown(Key key) const { return down_[key]; }

private:
    std::array<bool, 256> down_{};
};

} // namespace doom::app
