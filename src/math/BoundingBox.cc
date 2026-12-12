// Ported from linuxdoom-1.10/m_bbox.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "math/BoundingBox.h"

#include "math/Fixed.h"

namespace doom::math {

// The `else` is a quirk of the original, kept on purpose: the first point only moves left and bottom, so right and top
// stay at kLowest until a later point is beyond left or bottom.
void BoundingBox::add(Fixed x, Fixed y) {
    if (x < left) {
        left = x;
    } else if (x > right) {
        right = x;
    }

    if (y < bottom) {
        bottom = y;
    } else if (y > top) {
        top = y;
    }
}

} // namespace doom::math
