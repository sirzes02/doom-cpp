#include "math/Angle.h"

#include <catch2/catch_test_macros.hpp>

using doom::math::Angle;
using doom::math::kAngle180;
using doom::math::kAngle270;
using doom::math::kAngle45;
using doom::math::kAngle90;

TEST_CASE("Angle wraps around after a full turn", "[math]") {
    CHECK(kAngle270 + kAngle180 == kAngle90);
    CHECK(kAngle45 - kAngle90 == kAngle270 + kAngle45);
    CHECK(-kAngle90 == kAngle270);
}

TEST_CASE("Angle converts to fine angles", "[math]") {
    CHECK(kAngle90.fine() == 2048);
    CHECK(Angle::fromFine(4096) == kAngle180);
    CHECK(Angle::fromFine(8192) == Angle{});
}
