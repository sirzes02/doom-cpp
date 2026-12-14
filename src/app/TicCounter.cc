// Ported from linuxdoom-1.10/i_system.c and d_net.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "app/TicCounter.h"

#include <algorithm>
#include <chrono>

namespace doom::app {

int TicCounter::advanceTo(std::chrono::microseconds time) {
    constexpr auto kSecond = std::chrono::microseconds(std::chrono::seconds(1)).count();
    const auto tic = time.count() * kTicRate / kSecond;
    const auto elapsed = tic - lastTic_;
    lastTic_ = tic;

    return static_cast<int>(std::min<std::chrono::microseconds::rep>(elapsed, kMaxTics));
}

} // namespace doom::app
