#include "play/MapGeometry.h"

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/Map.h"

using doom::math::Fixed;
using doom::play::Box;
using doom::play::Sector;
using doom::play::Side;
using doom::play::Vertex;

namespace {

Vertex at(int x, int y) {
    return {.x = Fixed::fromInt(x), .y = Fixed::fromInt(y)};
}

bool isBehind(Vertex start, Vertex end, Vertex point) {
    return doom::play::isBehind({.start = &start, .end = &end}, point.x, point.y);
}

// If a line goes through a square of 20x20 around a point
bool crosses(Vertex start, Vertex end, Vertex center) {
    return doom::play::crosses({.start = &start, .end = &end}, Box::around(center.x, center.y, Fixed::fromInt(10)));
}

} // namespace

TEST_CASE("isBehind says the side of a line", "[play]") {
    // To the north, the front is at the east
    CHECK_FALSE(isBehind(at(0, 0), at(0, 100), at(5, 50)));
    CHECK(isBehind(at(0, 0), at(0, 100), at(-5, 50)));
    CHECK(isBehind(at(0, 100), at(0, 0), at(5, 50)));
    // To the east, at the south
    CHECK_FALSE(isBehind(at(0, 0), at(100, 0), at(50, -5)));
    CHECK(isBehind(at(0, 0), at(100, 0), at(50, 5)));
    CHECK(isBehind(at(100, 0), at(0, 0), at(50, -5)));
    // In diagonal, also farther than its ends
    CHECK_FALSE(isBehind(at(0, 0), at(100, 100), at(300, 200)));
    CHECK(isBehind(at(0, 0), at(100, 100), at(200, 300)));
    CHECK(isBehind(at(0, 0), at(100, 100), at(50, 50))); // over it
}

TEST_CASE("crosses says if a line goes through a box", "[play]") {
    CHECK(crosses(at(0, 0), at(0, 100), at(9, 50)));
    CHECK_FALSE(crosses(at(0, 0), at(0, 100), at(10, 50))); // only the edge
    CHECK_FALSE(crosses(at(0, 0), at(0, 100), at(9, 110)));
    CHECK(crosses(at(0, 0), at(100, 0), at(50, 9)));
    CHECK_FALSE(crosses(at(0, 0), at(100, 0), at(50, -10)));

    // The boxes of both overlap, but the diagonal goes by the corner
    CHECK(crosses(at(0, 0), at(100, 100), at(60, 45)));
    CHECK_FALSE(crosses(at(0, 0), at(100, 100), at(70, 45)));
    CHECK(crosses(at(0, 100), at(100, 0), at(60, 55)));
    CHECK_FALSE(crosses(at(0, 100), at(100, 0), at(70, 55)));
}

TEST_CASE("openingOf is the hole between two sectors", "[play]") {
    Sector low;
    low.floorHeight = Fixed::fromInt(0);
    low.ceilingHeight = Fixed::fromInt(72);
    Sector high;
    high.floorHeight = Fixed::fromInt(16);
    high.ceilingHeight = Fixed::fromInt(128);
    Side front;
    front.sector = &low;
    Side back;
    back.sector = &high;

    const auto opening = doom::play::openingOf({.front = &front, .back = &back});
    CHECK(opening.bottom == Fixed::fromInt(16));
    CHECK(opening.top == Fixed::fromInt(72));
    CHECK(opening.lowFloor == Fixed::fromInt(0));
}
