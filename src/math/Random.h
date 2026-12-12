// Ported from linuxdoom-1.10/m_random.h and m_random.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>

namespace doom::math {

// Walks through a fixed table of 256 numbers: the same calls always give the same results, which demos rely on.
// The original has two global sequences, P_Random for the simulation and M_Random for everything else. Here each one is
// its own object.
class Random {
public:
    // The next number, from 0 to 255.
    int next();

    // Back to the start of the table (M_ClearRandom).
    void reset() { index_ = 0; }

private:
    std::uint8_t index_ = 0;
};

} // namespace doom::math
