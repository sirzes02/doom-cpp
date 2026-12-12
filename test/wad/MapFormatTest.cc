#include "wad/MapFormat.h"

#include <array>
#include <cstddef>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>

#include "support/MakeWad.h"

using doom::testsupport::makeWad;
using doom::wad::findMapLump;
using doom::wad::MapLump;
using doom::wad::readLineDefs;
using doom::wad::readVertexes;
using doom::wad::WadFile;

TEST_CASE("findMapLump counts from the name of the map", "[wad]") {
    const WadFile wad(makeWad({{"E1M1", ""}, {"THINGS", "a"}, {"LINEDEFS", "bb"}, {"E1M2", ""}, {"THINGS", "ccc"}}));
    CHECK(findMapLump(wad, "E1M1", MapLump::LineDefs).size() == 2);
    CHECK(findMapLump(wad, "e1m2", MapLump::Things).size() == 3);
    CHECK_THROWS_AS(findMapLump(wad, "E1M3", MapLump::Things), std::runtime_error);
    CHECK_THROWS_AS(findMapLump(wad, "E1M2", MapLump::LineDefs), std::runtime_error);
}

TEST_CASE("readVertexes reads pairs of coordinates", "[wad]") {
    constexpr std::array kData = {std::byte{0x40}, std::byte{0x00}, std::byte{0xfe}, std::byte{0xff},
                                  std::byte{0x01}, std::byte{0x00}, std::byte{0x02}, std::byte{0x00}};
    const auto vertexes = readVertexes(kData);
    REQUIRE(vertexes.size() == 2);
    CHECK(vertexes[0].x == 64);
    CHECK(vertexes[0].y == -2);
    CHECK(vertexes[1].y == 2);
}

TEST_CASE("readLineDefs reads every field of a line", "[wad]") {
    constexpr std::array kData = {
        std::byte{0x01}, std::byte{0x00}, // start
        std::byte{0x02}, std::byte{0x00}, // end
        std::byte{0x04}, std::byte{0x00}, // flags
        std::byte{0x0b}, std::byte{0x00}, // special
        std::byte{0x07}, std::byte{0x00}, // tag
        std::byte{0x05}, std::byte{0x00}, // front side
        std::byte{0xff}, std::byte{0xff}, // back side
    };
    const auto lines = readLineDefs(kData);
    REQUIRE(lines.size() == 1);
    CHECK(lines[0].start == 1);
    CHECK(lines[0].end == 2);
    CHECK(lines[0].isTwoSided());
    CHECK(lines[0].special == 11);
    CHECK(lines[0].tag == 7);
    CHECK(lines[0].sides[0] == 5);
    CHECK(lines[0].sides[1] == -1);
}
