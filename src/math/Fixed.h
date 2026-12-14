// Ported from linuxdoom-1.10/m_fixed.h and m_fixed.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <compare>
#include <cstdint>

namespace doom::math {

// A number with 16 bits for the integer part and 16 for the fraction (16.16).
class Fixed {
public:
    static constexpr int kFractionBits = 16;

    constexpr Fixed() = default;

    // The number `value`: fromInt(3) is 3.0.
    static constexpr Fixed fromInt(std::int32_t value) { return Fixed{value * (1 << kFractionBits)}; }

    // The number stored as `raw`: fromRaw(0x18000) is 1.5.
    static constexpr Fixed fromRaw(std::int32_t raw) { return Fixed{raw}; }

    constexpr std::int32_t raw() const { return raw_; }

    // The integer part, rounded down: 1.5 -> 1, -1.5 -> -2.
    constexpr std::int32_t toInt() const { return raw_ >> kFractionBits; }

    constexpr Fixed operator-() const { return Fixed{-raw_}; }

    friend constexpr Fixed operator+(Fixed a, Fixed b) { return Fixed{a.raw_ + b.raw_}; }
    friend constexpr Fixed operator-(Fixed a, Fixed b) { return Fixed{a.raw_ - b.raw_}; }
    friend constexpr std::strong_ordering operator<=>(Fixed a, Fixed b) = default;

private:
    explicit constexpr Fixed(std::int32_t raw) : raw_{raw} {};

    std::int32_t raw_ = 0;
};

// Without its sign
constexpr Fixed absolute(Fixed value) {
    return value < Fixed{} ? -value : value;
}

// FixedMul
Fixed operator*(Fixed a, Fixed b);

// FixedDiv: a result that does not fit, division by zero included, becomes the largest or smallest Fixed.
Fixed operator/(Fixed a, Fixed b);

} // namespace doom::math
