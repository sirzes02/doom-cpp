// Ported from linuxdoom-1.10/r_bsp.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/ColumnClipper.h"

#include <cstddef>
#include <vector>

namespace doom::render {

std::vector<ColumnRange> ColumnClipper::visibleParts(ColumnRange range) const {
    std::vector<ColumnRange> parts;
    bool isOpen = false;

    for (int x = range.first; x <= range.last; ++x) {
        const bool isFree = !isCovered_[static_cast<std::size_t>(x)];

        if (isFree && isOpen) {
            parts.back().last = x;
        } else if (isFree) {
            parts.push_back({.first = x, .last = x});
        }

        isOpen = isFree;
    }

    return parts;
}

void ColumnClipper::cover(ColumnRange range) {
    for (int x = range.first; x <= range.last; ++x) {
        bool& isCovered = isCovered_[static_cast<std::size_t>(x)];
        covered_ += isCovered ? 0 : 1;
        isCovered = true;
    }
}

} // namespace doom::render
