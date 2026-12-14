#include "play/Trace.h"

#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::LineHit;
using doom::play::Map;

namespace {

// Two rooms of 64x64 with the vertical lines 0, 1 and 2 at x = 0, 64 and 128
Map twoRooms() {
    return doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
}

std::vector<LineHit> trace(const Map& map, int startX, int startY, int endX, int endY) {
    return doom::play::linesOnPath(map.blockMap, Fixed::fromInt(startX), Fixed::fromInt(startY), Fixed::fromInt(endX),
                                   Fixed::fromInt(endY));
}

} // namespace

TEST_CASE("linesOnPath finds the lines, the nearest first", "[play]") {
    const Map map = twoRooms();
    const auto hits = trace(map, 32, 32, 160, 32);
    REQUIRE(hits.size() == 2);
    CHECK(hits[0].line == &map.lines[1]);
    CHECK(hits[0].fraction == Fixed::fromRaw(0x4000)); // 32 of 128
    CHECK(hits[1].line == &map.lines[2]);
    CHECK(hits[1].fraction == Fixed::fromRaw(0xc000));

    const auto back = trace(map, 160, 32, 32, 32);
    REQUIRE(back.size() == 2);
    CHECK(back[0].line == &map.lines[2]);
    CHECK(back[1].line == &map.lines[1]);
}

TEST_CASE("linesOnPath does not find what is not in the path", "[play]") {
    const Map map = twoRooms();
    CHECK(trace(map, 32, 32, 60, 32).empty());     // before the line
    CHECK(trace(map, 32, 10, 32, 60).empty());     // parallel to it
    CHECK(trace(map, 32, 70, 100, 90).empty());    // over its end
    CHECK(trace(map, 60, 32, 68, 32).size() == 1); // a short one
    CHECK(trace(map, 60, 32, 68, 36).size() == 1);
}

TEST_CASE("linesOnPath goes through the blocks in diagonal", "[play]") {
    const Map map = twoRooms();
    // It starts out of the map, where there are no blocks, and it goes over the end of the other two lines
    const auto hits = trace(map, -300, -290, 300, 310);
    REQUIRE(hits.size() == 1);
    CHECK(hits[0].line == &map.lines.front());
    CHECK(trace(map, -100, 60, 200, 10).size() == 3);
    CHECK(trace(map, 200, 10, -100, 60).size() == 3);
    // It starts at the edge of a block, (-8, -8)
    CHECK(trace(map, -8, 32, 32, 32).size() == 1);
}
