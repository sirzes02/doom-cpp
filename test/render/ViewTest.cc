#include "render/View.h"

#include <cstdlib>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"

using doom::math::Angle;
using doom::math::Fixed;
using doom::math::kAngle180;
using doom::math::kAngle270;
using doom::math::kAngle45;
using doom::math::kAngle90;
using doom::render::View;

namespace {

constexpr Fixed at(int value) {
    return Fixed::fromInt(value);
}

// The table has steps, so the angles can be off by a little: here, less than a tenth of a degree
bool isNear(Angle a, Angle b) {
    const Angle difference = a - b;
    return difference < Angle::fromRaw(0x120000) || -difference < Angle::fromRaw(0x120000);
}

} // namespace

TEST_CASE("View finds the direction of a point in the 8 slices of the turn", "[render]") {
    View view;
    view.setCamera({.x = at(100), .y = at(50), .z = Fixed{}, .angle = Angle{}});
    CHECK(view.angleTo(at(100), at(50)) == Angle{});
    CHECK(isNear(view.angleTo(at(200), at(50)), Angle{}));
    CHECK(isNear(view.angleTo(at(200), at(150)), kAngle45));
    CHECK(isNear(view.angleTo(at(100), at(150)), kAngle90));
    CHECK(isNear(view.angleTo(at(0), at(150)), kAngle90 + kAngle45));
    CHECK(isNear(view.angleTo(at(0), at(50)), kAngle180));
    CHECK(isNear(view.angleTo(at(0), at(-50)), kAngle180 + kAngle45));
    CHECK(isNear(view.angleTo(at(100), at(-50)), kAngle270));
    CHECK(isNear(view.angleTo(at(200), at(-50)), -kAngle45));

    // Between those, one point in each slice: 30 degrees from the nearest axis is a slope of 0.577
    const Angle angle30 = Angle::fromRaw(0x15555555);
    CHECK(isNear(view.angleTo(at(1100), at(627)), angle30));
    CHECK(isNear(view.angleTo(at(677), at(1050)), kAngle90 - angle30));
    CHECK(isNear(view.angleTo(at(-477), at(1050)), kAngle90 + angle30));
    CHECK(isNear(view.angleTo(at(-900), at(627)), kAngle180 - angle30));
    CHECK(isNear(view.angleTo(at(-900), at(-527)), kAngle180 + angle30));
    CHECK(isNear(view.angleTo(at(-477), at(-950)), kAngle270 - angle30));
    CHECK(isNear(view.angleTo(at(677), at(-950)), kAngle270 + angle30));
    CHECK(isNear(view.angleTo(at(1100), at(-527)), -angle30));
}

TEST_CASE("View measures distances without a square root", "[render]") {
    View view;
    view.setCamera({.x = at(100), .y = at(50), .z = Fixed{}, .angle = Angle{}});
    CHECK(view.distanceTo(at(100), at(50)) == Fixed{});
    CHECK(view.distanceTo(at(164), at(50)).toInt() == 64);
    const int diagonal = view.distanceTo(at(400), at(450)).toInt(); // 300 and 400: exactly 500
    CHECK(std::abs(diagonal - 500) <= 1);
}

TEST_CASE("View puts 90 degrees across the screen", "[render]") {
    const View view;
    CHECK(view.columnAt(Angle{}) == View::kCenterX);
    CHECK(view.columnAt(kAngle45 + Angle::fromFine(8)) == 0);
    CHECK(view.columnAt(kAngle90 - Angle::fromFine(1)) == 0);
    CHECK(view.columnAt(-kAngle45 - Angle::fromFine(8)) == View::kWidth);
    CHECK(view.columnAt(-kAngle90) == View::kWidth);
    CHECK(isNear(view.angleOf(0), kAngle45));
    CHECK(isNear(view.angleOf(View::kCenterX), Angle{}));
    CHECK(isNear(view.angleOf(View::kWidth), -kAngle45));
}

TEST_CASE("View finds the columns between two directions", "[render]") {
    View view;
    view.setCamera({.x = Fixed{}, .y = Fixed{}, .z = Fixed{}, .angle = kAngle90});
    const Angle small = Angle::fromRaw(0x10000000); // 22.5 degrees
    const auto columns = [&](Angle start, Angle end) {
        const auto range = view.columnsBetween(start, end);
        return range ? std::vector<int>{range->first, range->last} : std::vector<int>{};
    };

    // Inside the screen, and more than all of it
    CHECK(columns(kAngle90 + small, kAngle90 - small) == std::vector<int>{94, 226});
    CHECK(columns(kAngle180 - small, small) == std::vector<int>{0, View::kWidth - 1});
    // Cut at the left edge and at the right one
    CHECK(columns(kAngle180, kAngle90) == std::vector<int>{0, View::kCenterX - 1});
    CHECK(columns(kAngle90, Angle{}) == std::vector<int>{View::kCenterX, View::kWidth - 1});

    CHECK(columns(kAngle180, kAngle180 - small).empty()); // out, at the left
    CHECK(columns(small, Angle{}).empty());               // out, at the right
    CHECK(columns(-kAngle45, -kAngle90).empty());         // behind
    CHECK(columns(kAngle90, kAngle90).empty());           // between two columns
}
