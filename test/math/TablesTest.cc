#include "math/Tables.h"

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"

using doom::math::Angle;
using doom::math::cosine;
using doom::math::Fixed;
using doom::math::kAngle180;
using doom::math::kAngle45;
using doom::math::kAngle90;
using doom::math::sine;
using doom::math::slopeToAngle;
using doom::math::tangent;

TEST_CASE("sine and cosine read the original table", "[math]") {
    CHECK(sine(Angle{}).raw() == 25); // not 0: the table is sampled half a step ahead
    CHECK(sine(kAngle90).raw() == 65535);
    CHECK(sine(kAngle180).raw() == -25);
    CHECK(cosine(Angle{}).raw() == 65535);
    CHECK(cosine(kAngle180).raw() == -65535);
}

TEST_CASE("cosine reaches the end of the table", "[math]") {
    CHECK(cosine(Angle::fromFine(8191)).raw() == 65535);
}

TEST_CASE("tangent covers from -90 to 90 degrees", "[math]") {
    CHECK(tangent(-kAngle90).raw() == -170910304);
    CHECK(tangent(Angle{}).raw() == 25);
    CHECK(tangent(Angle::fromFine(2047)).raw() == 170910304);
}

TEST_CASE("slopeToAngle turns a slope into an angle", "[math]") {
    CHECK(slopeToAngle(Fixed::fromInt(0), Fixed::fromInt(10)) == Angle{});
    CHECK(slopeToAngle(Fixed::fromInt(10), Fixed::fromInt(10)) == kAngle45);
    CHECK(slopeToAngle(Fixed::fromInt(5), Fixed::fromInt(10)).raw() == 316933408); // 26.57 degrees
}

TEST_CASE("slopeToAngle answers 45 degrees when the run is almost zero", "[math]") {
    CHECK(slopeToAngle(Fixed::fromRaw(1), Fixed::fromRaw(511)) == kAngle45);
}
