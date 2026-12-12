#include "app/MapSvg.h"

#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "wad/MapFormat.h"

using Catch::Matchers::ContainsSubstring;
using doom::app::mapToSvg;
using doom::wad::MapLineDef;
using doom::wad::MapVertex;

TEST_CASE("mapToSvg draws the lines with y upside down", "[app]") {
    const std::vector<MapVertex> vertexes = {{.x = 0, .y = 0}, {.x = 100, .y = 50}};
    const std::vector<MapLineDef> lines = {{.start = 0, .end = 1}, {.start = 1, .end = 0, .flags = 4}};
    const auto svg = mapToSvg(vertexes, lines);
    CHECK_THAT(svg, ContainsSubstring("viewBox=\"-64 -114 228 178\""));
    CHECK_THAT(svg, ContainsSubstring("x2=\"100\" y2=\"-50\" stroke=\"red\""));
    CHECK_THAT(svg, ContainsSubstring("stroke=\"gray\""));
}

TEST_CASE("mapToSvg rejects a damaged map", "[app]") {
    const std::vector<MapVertex> vertexes = {{.x = 0, .y = 0}};
    const std::vector<MapLineDef> lines = {{.start = 0, .end = 1}};
    CHECK_THROWS_AS(mapToSvg(vertexes, lines), std::runtime_error);
    CHECK_THROWS_AS(mapToSvg({}, {}), std::runtime_error);
}
