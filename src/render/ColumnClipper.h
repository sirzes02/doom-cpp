// Ported from linuxdoom-1.10/r_bsp.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <vector>

#include "render/View.h"

namespace doom::render {

// Some columns of the screen in a row, both ends included (cliprange_t).
struct ColumnRange {
    int first = 0;
    int last = 0;
};

// Remembers which columns a solid wall already covers: what is behind it cannot be seen. The original keeps a sorted
// list of ranges (solidsegs) that can get full. One mark per column gives the same answers and is simpler.
class ColumnClipper {
public:
    // The parts of a range that are still free, from left to right.
    std::vector<ColumnRange> visibleParts(ColumnRange range) const;

    void cover(ColumnRange range);

    // True if nothing else can be seen.
    bool isFull() const { return covered_ == View::kWidth; }

private:
    std::array<bool, View::kWidth> isCovered_{};
    int covered_ = 0;
};

} // namespace doom::render
