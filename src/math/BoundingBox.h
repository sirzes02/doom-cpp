// Ported from linuxdoom-1.10/m_bbox.h and m_bbox.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>
#include <limits>

#include "math/Fixed.h"

namespace doom::math {

// The smallest rectangle around some points of the map, where y grows upwards.
struct BoundingBox {
    static constexpr Fixed kLowest = Fixed::fromRaw(std::numeric_limits<std::int32_t>::min());
    static constexpr Fixed kHighest = Fixed::fromRaw(std::numeric_limits<std::int32_t>::max());

    // A new box is empty, with its sides swapped, so any point moves them (M_ClearBox).
    Fixed top = kLowest;
    Fixed bottom = kHighest;
    Fixed left = kHighest;
    Fixed right = kLowest;

    // Grows the box to hold the point (M_AddToBox).
    void add(Fixed x, Fixed y);
};

} // namespace doom::math
