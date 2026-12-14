#include "wad/MapFormat.h"

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "support/MakeWad.h"

using doom::testsupport::makeWad;
using doom::wad::findMapLump;
using doom::wad::MapLump;
using doom::wad::readLineDefs;
using doom::wad::readNodes;
using doom::wad::readSegs;
using doom::wad::readSubSectors;
using doom::wad::readThings;
using doom::wad::readVertexes;
using doom::wad::WadFile;

namespace {

// The numbers 0, 1, 2... of 2 bytes each, so that the value of a field says its position
std::vector<std::byte> countingNumbers(std::size_t count) {
    std::vector<std::byte> bytes;
    for (std::size_t i = 0; i < count; ++i) {
        bytes.push_back(static_cast<std::byte>(i));
        bytes.push_back(std::byte{0});
    }
    return bytes;
}

} // namespace

TEST_CASE("readThings reads every field of a thing", "[wad]") {
    const auto things = readThings(countingNumbers(10));
    REQUIRE(things.size() == 2);
    CHECK(things[0].x == 0);
    CHECK(things[0].y == 1);
    CHECK(things[0].angle == 2);
    CHECK(things[0].type == 3);
    CHECK(things[0].options == 4);
    CHECK(things[1].x == 5);
}

TEST_CASE("readSegs reads every field of a seg", "[wad]") {
    const auto segs = readSegs(countingNumbers(12));
    REQUIRE(segs.size() == 2);
    CHECK(segs[0].start == 0);
    CHECK(segs[0].end == 1);
    CHECK(segs[0].angle == 2);
    CHECK(segs[0].line == 3);
    CHECK(segs[0].side == 4);
    CHECK(segs[0].offset == 5);
    CHECK(segs[1].start == 6);
}

TEST_CASE("readSubSectors reads how many segs and the first one", "[wad]") {
    const auto subSectors = readSubSectors(countingNumbers(4));
    REQUIRE(subSectors.size() == 2);
    CHECK(subSectors[1].segCount == 2);
    CHECK(subSectors[1].firstSeg == 3);
}

TEST_CASE("readNodes reads every field of a node", "[wad]") {
    const auto nodes = readNodes(countingNumbers(28));
    REQUIRE(nodes.size() == 2);
    CHECK(nodes[0].x == 0);
    CHECK(nodes[0].y == 1);
    CHECK(nodes[0].dx == 2);
    CHECK(nodes[0].dy == 3);
    CHECK(nodes[0].boxes[0].top == 4);
    CHECK(nodes[0].boxes[1].right == 11);
    CHECK(nodes[0].children[0] == 12);
    CHECK(nodes[0].children[1] == 13);
    CHECK(nodes[1].x == 14);
}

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
