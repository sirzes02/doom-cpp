// Ported from linuxdoom-1.10/p_maputl.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/MapGeometry.h"

#include <algorithm>

#include "math/Fixed.h"
#include "play/Map.h"

namespace doom::play {

using math::Fixed;

bool isBehind(const Line& line, Fixed x, Fixed y) {
    const Fixed lineX = line.end->x - line.start->x;
    const Fixed lineY = line.end->y - line.start->y;

    // Vertical and horizontal lines only need a comparison
    if (lineX == Fixed{}) {
        return x <= line.start->x ? lineY > Fixed{} : lineY < Fixed{};
    }

    if (lineY == Fixed{}) {
        return y <= line.start->y ? lineX < Fixed{} : lineX > Fixed{};
    }

    const Fixed left = Fixed::fromRaw(lineY.toInt()) * (x - line.start->x);
    const Fixed right = (y - line.start->y) * Fixed::fromRaw(lineX.toInt());

    return right >= left;
}

bool crosses(const Line& line, const Box& box) {
    const auto [left, right] = std::minmax({line.start->x, line.end->x});
    const auto [bottom, top] = std::minmax({line.start->y, line.end->y});

    if (box.right <= left || box.left >= right || box.top <= bottom || box.bottom >= top) {
        return false;
    }

    // Now it is enough to look at two opposite corners: it crosses if they are at different sides. They are the ones
    // that are farther from the line, so they depend on its slope
    const bool isRising = (line.end->x > line.start->x) == (line.end->y > line.start->y);

    return isRising ? isBehind(line, box.left, box.top) != isBehind(line, box.right, box.bottom)
                    : isBehind(line, box.right, box.top) != isBehind(line, box.left, box.bottom);
}

Fixed approximateDistance(Fixed x, Fixed y) {
    const auto [shortest, longest] = std::minmax({absolute(x), absolute(y)});

    return longest + shortest - Fixed::fromRaw(shortest.raw() >> 1);
}

Opening openingOf(const Line& line) {
    const Sector& front = *line.front->sector;
    const Sector& back = *line.back->sector;

    return {.bottom = std::max(front.floorHeight, back.floorHeight),
            .top = std::min(front.ceilingHeight, back.ceilingHeight),
            .lowFloor = std::min(front.floorHeight, back.floorHeight)};
}

} // namespace doom::play
