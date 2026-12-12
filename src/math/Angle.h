// Ported from linuxdoom-1.10/tables.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <compare>
#include <cstdint>

namespace doom::math {

// An angle as a fraction of a full turn in 32 bits (angle_t, "binary angle measurement"): 0 is east, 0x40000000 is
// north. Going past a full turn overflows back to 0, which unsigned integers do by definition.
class Angle {
public:
    // The lookup tables split a turn into 8192 fine angles (FINEANGLES): the high 13 bits (ANGLETOFINESHIFT).
    static constexpr int kFineShift = 19;

    constexpr Angle() = default;

    static constexpr Angle fromRaw(std::uint32_t raw) { return Angle{raw}; }
    static constexpr Angle fromFine(std::uint32_t fine) { return Angle{fine << kFineShift}; }

    constexpr std::uint32_t raw() const { return raw_; }

    // From 0 to 8191.
    constexpr std::uint32_t fine() const { return raw_ >> kFineShift; }

    constexpr Angle operator-() const { return Angle{0 - raw_}; }

    friend constexpr Angle operator+(Angle a, Angle b) { return Angle{a.raw_ + b.raw_}; }
    friend constexpr Angle operator-(Angle a, Angle b) { return Angle{a.raw_ - b.raw_}; }
    friend constexpr std::strong_ordering operator<=>(Angle a, Angle b) = default;

private:
    explicit constexpr Angle(std::uint32_t raw) : raw_{raw} {};

    std::uint32_t raw_ = 0;
};

inline constexpr Angle kAngle45 = Angle::fromRaw(0x20000000);
inline constexpr Angle kAngle90 = Angle::fromRaw(0x40000000);
inline constexpr Angle kAngle180 = Angle::fromRaw(0x80000000);
inline constexpr Angle kAngle270 = Angle::fromRaw(0xc0000000);

} // namespace doom::math
