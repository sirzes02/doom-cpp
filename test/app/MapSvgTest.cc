#include "app/MapSvg.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "wad/MapFormat.h"

using Catch::Matchers::ContainsSubstring;
using doom::app::colorSubSectors;
using doom::app::mapToSvg;
using doom::wad::MapLineDef;
using doom::wad::MapSeg;
using doom::wad::MapSubSector;
using doom::wad::MapVertex;

TEST_CASE("mapToSvg draws the lines with y upside down", "[app]") {
    const std::vector<MapVertex> vertexes = {{.x = 0, .y = 0}, {.x = 100, .y = 50}};
    const std::vector<MapLineDef> lines = {{.start = 0, .end = 1}, {.start = 1, .end = 0, .flags = 4}};
    const auto svg = mapToSvg(vertexes, lines);
    CHECK_THAT(svg, ContainsSubstring("viewBox=\"-64 -114 228 178\""));
    CHECK_THAT(svg, ContainsSubstring("x2=\"100\" y2=\"-50\" stroke=\"white\""));
    CHECK_THAT(svg, ContainsSubstring("stroke=\"gray\""));
}

TEST_CASE("mapToSvg rejects a damaged map", "[app]") {
    const std::vector<MapVertex> vertexes = {{.x = 0, .y = 0}};
    const std::vector<MapLineDef> lines = {{.start = 0, .end = 1}};
    CHECK_THROWS_AS(mapToSvg(vertexes, lines), std::runtime_error);
    CHECK_THROWS_AS(mapToSvg({}, {}), std::runtime_error);
}

TEST_CASE("colorSubSectors goes from red to blue in the order given", "[app]") {
    const std::vector<MapVertex> vertexes = {{.x = 0, .y = 0}, {.x = 8, .y = 0}, {.x = 8, .y = 8}};
    const std::vector<MapSeg> segs = {{.start = 0, .end = 1}, {.start = 1, .end = 2}, {.start = 2, .end = 0}};
    const std::vector<MapSubSector> subSectors = {{.segCount = 1, .firstSeg = 0}, {.segCount = 2, .firstSeg = 1}};
    const std::vector<std::size_t> order = {1, 0};

    const auto areas = colorSubSectors(vertexes, segs, subSectors, order);
    REQUIRE(areas.size() == 2);
    CHECK(areas[0].distance == 0);
    CHECK(areas[0].corners.size() == 4);
    CHECK(areas[1].distance == 127);
    CHECK_THAT(mapToSvg(vertexes, {}, areas), ContainsSubstring("points=\"8,0 8,-8 8,-8 0,0 \" fill=\"rgb(255,60,0)"));
}
