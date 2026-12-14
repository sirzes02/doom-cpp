// Ported from linuxdoom-1.10/r_main.c and r_bsp.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/View.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"

namespace doom::render {

using math::Angle;
using math::Fixed;
using math::kAngle180;
using math::kAngle270;
using math::kAngle45;
using math::kAngle90;

namespace {

Fixed absolute(Fixed value) {
    return value < Fixed{} ? -value : value;
}

} // namespace

// R_InitTextureMapping
View::View() {
    // The distance to a screen where 45 degrees are seen at its edge
    const Fixed focalLength = Fixed::fromInt(kCenterX) / math::tangent(Angle::fromFine(kAngle45.fine()));

    for (std::size_t i = 0; i < kHalfTurn; ++i) {
        const Angle angle = Angle::fromFine(static_cast<std::uint32_t>(i)) - kAngle90;
        const Fixed slope = math::tangent(angle);

        // Too far to the side: the multiplication could overflow
        if (slope > Fixed::fromInt(2)) {
            angleColumns_[i] = -1;
        } else if (slope < Fixed::fromInt(-2)) {
            angleColumns_[i] = kWidth + 1;
        } else {
            // Rounded up, to the next column
            const Fixed column = Fixed::fromInt(kCenterX) - (slope * focalLength) + Fixed::fromRaw(0xffff);
            angleColumns_[i] = std::clamp(column.toInt(), -1, kWidth + 1);
        }
    }

    // The other way around: the first angle, from the right, that falls on each column or before it
    for (std::size_t column = 0; column < columnAngles_.size(); ++column) {
        std::size_t i = 0;

        while (std::cmp_greater(angleColumns_[i], column)) {
            ++i;
        }
        columnAngles_[column] = Angle::fromFine(static_cast<std::uint32_t>(i)) - kAngle90;
    }

    for (int& column : angleColumns_) {
        column = std::clamp(column, 0, kWidth);
    }
}

// The table only has the angles from 0 to 45 degrees, so each of the 8 slices of the turn becomes that one
Angle View::angleTo(Fixed x, Fixed y) const {
    const Fixed dx = x - camera_.x;
    const Fixed dy = y - camera_.y;
    const Fixed width = absolute(dx);
    const Fixed height = absolute(dy);
    constexpr Angle kOne = Angle::fromRaw(1);

    if (dx == Fixed{} && dy == Fixed{}) {
        return {};
    }

    if (width > height) {
        const Angle angle = math::slopeToAngle(height, width);

        if (dx >= Fixed{}) {
            return dy >= Fixed{} ? angle : -angle;
        }

        return dy >= Fixed{} ? kAngle180 - kOne - angle : kAngle180 + angle;
    }

    const Angle angle = math::slopeToAngle(width, height);

    if (dy >= Fixed{}) {
        return dx >= Fixed{} ? kAngle90 - kOne - angle : kAngle90 + angle;
    }

    return dx >= Fixed{} ? kAngle270 + angle : kAngle270 - kOne - angle;
}

// With the angle of the point, its longest side and a sine give the distance without a square root
Fixed View::distanceTo(Fixed x, Fixed y) const {
    const Fixed dx = absolute(x - camera_.x);
    const Fixed dy = absolute(y - camera_.y);
    const Fixed longest = std::max(dx, dy);

    // The original reads outside its table here
    if (longest == Fixed{}) {
        return {};
    }

    const Angle angle = math::arcTangent(std::min(dx, dy) / longest);

    return longest / math::cosine(angle);
}

int View::columnAt(Angle angle) const {
    return angleColumns_[(angle + kAngle90).fine()];
}

// R_AddLine and R_CheckBBox do the same here
std::optional<ColumnRange> View::columnsBetween(Angle start, Angle end) const {
    const Angle edge = angleOf(0); // the left edge of the view, 45 degrees
    const Angle span = start - end;

    // From the center of the view, and cut at its edges
    Angle left = start - camera_.angle;
    Angle right = end - camera_.angle;

    if (left + edge > edge + edge) {
        if (left - edge >= span) {
            return std::nullopt;
        }

        left = edge;
    }

    if (edge - right > edge + edge) {
        if (-edge - right >= span) {
            return std::nullopt;
        }

        right = -edge;
    }

    const int first = columnAt(left);
    const int last = columnAt(right) - 1;

    if (first > last) {
        return std::nullopt; // between two columns
    }

    return ColumnRange{.first = first, .last = last};
}

} // namespace doom::render
