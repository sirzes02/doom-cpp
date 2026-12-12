#include "math/BoundingBox.h"

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"

using doom::math::BoundingBox;
using doom::math::Fixed;

TEST_CASE("BoundingBox grows to hold its points", "[math]") {
    BoundingBox box;
    box.add(Fixed::fromInt(0), Fixed::fromInt(0));
    box.add(Fixed::fromInt(64), Fixed::fromInt(32));
    box.add(Fixed::fromInt(-16), Fixed::fromInt(8));

    CHECK(box.left == Fixed::fromInt(-16));
    CHECK(box.right == Fixed::fromInt(64));
    CHECK(box.bottom == Fixed::fromInt(0));
    CHECK(box.top == Fixed::fromInt(32));
}

TEST_CASE("BoundingBox ignores a point inside it", "[math]") {
    BoundingBox box;
    box.add(Fixed::fromInt(0), Fixed::fromInt(0));
    box.add(Fixed::fromInt(64), Fixed::fromInt(64));
    box.add(Fixed::fromInt(10), Fixed::fromInt(10));

    CHECK(box.left == Fixed::fromInt(0));
    CHECK(box.right == Fixed::fromInt(64));
}

TEST_CASE("BoundingBox keeps the original's quirk with the first point", "[math]") {
    BoundingBox box;
    box.add(Fixed::fromInt(64), Fixed::fromInt(64));
    box.add(Fixed::fromInt(0), Fixed::fromInt(0));
    CHECK(box.right == BoundingBox::kLowest); // not 64

    box.add(Fixed::fromInt(64), Fixed::fromInt(64));
    CHECK(box.right == Fixed::fromInt(64));
}
