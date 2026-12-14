// Ported from linuxdoom-1.10/i_system.c and d_net.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <chrono>

namespace doom::app {

// Doom's time goes in tics, 35 per second (TICRATE). Everything in the game moves once per tic.
inline constexpr int kTicRate = 35;

// Says how many tics the game has to run to keep up with the time.
class TicCounter {
public:
    // After a pause longer than this, such as dragging the window, the game goes on from where it was instead of
    // running all the tics it missed. It is BACKUPTICS, the original's limit
    static constexpr int kMaxTics = 12;

    // The tics between the last call and now. `time` counts from the start of the game.
    int advanceTo(std::chrono::microseconds time);

private:
    std::chrono::microseconds::rep lastTic_ = 0;
};

} // namespace doom::app
