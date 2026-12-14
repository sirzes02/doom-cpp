// Ported from linuxdoom-1.10/tables.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "math/Tables.h"

#include <algorithm>
#include <cstdint>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/TableData.h"

namespace doom::math {

namespace {

// SLOPERANGE: the steps between a flat line and one at 45 degrees
constexpr std::uint32_t kSlopeRange = 2048;

// SlopeDiv: num / den in steps of 1/2048. The shifts keep it in 32 bits and lose some precision, like the original.
std::uint32_t slopeDiv(std::uint32_t num, std::uint32_t den) {
    if (den < 512) {
        return kSlopeRange;
    }

    return std::min((num << 3) / (den >> 8), kSlopeRange);
}

} // namespace

Fixed sine(Angle angle) {
    return Fixed::fromRaw(kFineSine[angle.fine()]);
}

Fixed cosine(Angle angle) {
    // A cosine is a sine 90 degrees ahead: the table has an extra quarter turn so this never goes past its end
    return Fixed::fromRaw(kFineSine[angle.fine() + kAngle90.fine()]);
}

Fixed tangent(Angle angle) {
    // The table starts at -90 degrees
    return Fixed::fromRaw(kFineTangent[(angle + kAngle90).fine()]);
}

Angle slopeToAngle(Fixed rise, Fixed run) {
    const auto num = static_cast<std::uint32_t>(rise.raw());
    const auto den = static_cast<std::uint32_t>(run.raw());

    return Angle::fromRaw(kSlopeToAngle[slopeDiv(num, den)]);
}

// The table only has the angles from 0 to 45 degrees, so each of the 8 slices of the turn becomes that one
Angle directionOf(Fixed x, Fixed y) {
    const Fixed width = absolute(x);
    const Fixed height = absolute(y);
    constexpr Angle kOne = Angle::fromRaw(1);

    if (x == Fixed{} && y == Fixed{}) {
        return {};
    }

    if (width > height) {
        const Angle angle = slopeToAngle(height, width);

        if (x >= Fixed{}) {
            return y >= Fixed{} ? angle : -angle;
        }

        return y >= Fixed{} ? kAngle180 - kOne - angle : kAngle180 + angle;
    }

    const Angle angle = slopeToAngle(width, height);

    if (y >= Fixed{}) {
        return x >= Fixed{} ? kAngle90 - kOne - angle : kAngle90 + angle;
    }

    return x >= Fixed{} ? kAngle270 + angle : kAngle270 - kOne - angle;
}

Angle arcTangent(Fixed slope) {
    // DBITS: from the 65536 steps of Fixed to the 2048 of the table
    constexpr int kShift = 5;
    return Angle::fromRaw(kSlopeToAngle[static_cast<std::uint32_t>(slope.raw()) >> kShift]);
}

} // namespace doom::math
