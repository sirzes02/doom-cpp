// Ported from linuxdoom-1.10/m_fixed.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "math/Fixed.h"

#include <cstdint>
#include <cstdlib>
#include <limits>

namespace doom::math {

Fixed operator*(Fixed a, Fixed b) {
    const std::int64_t product = std::int64_t{a.raw()} * std::int64_t{b.raw()};
    return Fixed::fromRaw(static_cast<std::int32_t>(product >> Fixed::kFractionBits));
}

Fixed operator/(Fixed a, Fixed b) {
    const std::int64_t dividend = a.raw();
    const std::int64_t divisor = b.raw();

    // The original's overflow check: true when the result would be 2^14 or more, and when dividing by zero
    if ((std::abs(dividend) >> 14) >= std::abs(divisor)) {
        const bool negative = (a.raw() ^ b.raw()) < 0;
        return Fixed::fromRaw(negative ? std::numeric_limits<std::int32_t>::min()
                                       : std::numeric_limits<std::int32_t>::max());
    }

    // The original divides with double; with 64-bit integers the result is the same
    return Fixed::fromRaw(static_cast<std::int32_t>(dividend * (1 << Fixed::kFractionBits) / divisor));
}

} // namespace doom::math
