#include "math/Fixed.h"

#include <cstdint>
#include <limits>

#include <catch2/catch_test_macros.hpp>

using doom::math::Fixed;

namespace {

constexpr Fixed kHalf = Fixed::fromRaw(0x8000);

} // namespace

TEST_CASE("Fixed keeps the integer in the high 16 bits", "[math]") {
    CHECK(Fixed::fromInt(1).raw() == 65536);
    CHECK(Fixed::fromInt(-2).raw() == -131072);
    CHECK((Fixed::fromInt(1) + kHalf).raw() == 0x18000);
}

TEST_CASE("Fixed::toInt rounds down", "[math]") {
    CHECK((Fixed::fromInt(1) + kHalf).toInt() == 1);
    CHECK((-Fixed::fromInt(1) - kHalf).toInt() == -2);
}

TEST_CASE("Fixed multiplies", "[math]") {
    CHECK(Fixed::fromInt(3) * kHalf == Fixed::fromInt(1) + kHalf);
    CHECK(Fixed::fromInt(-3) * Fixed::fromInt(4) == Fixed::fromInt(-12));
}

TEST_CASE("Fixed divides", "[math]") {
    CHECK(Fixed::fromInt(1) / Fixed::fromInt(2) == kHalf);
    CHECK((Fixed::fromInt(1) / Fixed::fromInt(3)).raw() == 21845);
    CHECK((Fixed::fromInt(-1) / Fixed::fromInt(3)).raw() == -21845);
}

TEST_CASE("Fixed division saturates instead of overflowing", "[math]") {
    CHECK((Fixed::fromInt(1) / Fixed{}).raw() == std::numeric_limits<std::int32_t>::max());
    CHECK((Fixed::fromInt(-1) / Fixed{}).raw() == std::numeric_limits<std::int32_t>::min());
    CHECK((Fixed::fromInt(20000) / Fixed::fromInt(1)).raw() == std::numeric_limits<std::int32_t>::max());
}

TEST_CASE("Fixed compares", "[math]") {
    CHECK(kHalf < Fixed::fromInt(1));
    CHECK(Fixed::fromInt(-1) < Fixed{});
    CHECK(Fixed::fromInt(2) >= Fixed::fromInt(2));
}
