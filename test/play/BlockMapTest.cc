#include "play/BlockMap.h"

#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::BlockMap;
using doom::play::Line;

TEST_CASE("BlockMap knows the lines of each block", "[play]") {
    const auto map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    const BlockMap& blocks = map.blockMap;
    const Line* first = map.lines.data();

    // It starts at -8, so the second block starts at 120
    CHECK(blocks.columnOf(Fixed::fromInt(119)) == 0);
    CHECK(blocks.columnOf(Fixed::fromInt(120)) == 1);
    CHECK(blocks.columnOf(Fixed::fromInt(-9)) == -1);
    CHECK(blocks.rowOf(Fixed::fromInt(0)) == 0);

    // The 0 at the start of each list is also the line 0
    const auto left = blocks.linesAt(0, 0);
    CHECK(std::vector<const Line*>(left.begin(), left.end()) == std::vector<const Line*>{first, first, first + 1});
    const auto right = blocks.linesAt(1, 0);
    CHECK(std::vector<const Line*>(right.begin(), right.end()) == std::vector<const Line*>{first, first + 2});

    CHECK(blocks.linesAt(-1, 0).empty());
    CHECK(blocks.linesAt(2, 0).empty());
    CHECK(blocks.linesAt(0, -1).empty());
    CHECK(blocks.linesAt(0, 1).empty());
}

TEST_CASE("BlockMap rejects a damaged lump", "[play]") {
    std::vector<Line> lines(1);
    const auto load = [&](const std::string& data) { return BlockMap(std::as_bytes(std::span(data)), lines); };
    using doom::testsupport::numbers;

    CHECK_NOTHROW(load(numbers({0, 0, 1, 1, 5, 0, -1})));
    CHECK_THROWS_AS(load(""), std::out_of_range);
    CHECK_THROWS_AS(load(numbers({0, 0, -1, 1})), std::out_of_range);
    CHECK_THROWS_AS(load(numbers({0, 0, 1, 1, 5, 0})), std::out_of_range);        // a list without an end
    CHECK_THROWS_AS(load(numbers({0, 0, 1, 1, 5, 0, 1, -1})), std::out_of_range); // there is no line 1
}
