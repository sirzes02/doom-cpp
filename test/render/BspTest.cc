#include "render/Bsp.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "wad/MapFormat.h"

using doom::math::Fixed;
using doom::render::Bsp;
using doom::render::sideOf;
using doom::wad::MapNode;

namespace {

constexpr Fixed at(int value) {
    return Fixed::fromInt(value);
}

// Three subsectors: 0 for x > 0, and to its left 1 for y > 0 and 2 for y < 0
std::vector<MapNode> makeNodes() {
    constexpr auto kLeaf = MapNode::kSubSector;
    return {
        {.dx = -1, .children = {kLeaf | 1, kLeaf | 2}}, // along y = 0, towards the west
        {.dy = 1, .children = {kLeaf | 0, 0}},          // along x = 0, towards the north
    };
}

} // namespace

TEST_CASE("sideOf tells the right of a line from its left", "[render]") {
    const MapNode north{.x = 10, .dy = 5};
    CHECK(sideOf(at(11), at(0), north) == 0);
    CHECK(sideOf(at(9), at(0), north) == 1);
    CHECK(sideOf(at(10), at(0), north) == 1); // on the line

    const MapNode east{.y = 10, .dx = 5};
    CHECK(sideOf(at(0), at(9), east) == 0);
    CHECK(sideOf(at(0), at(11), east) == 1);

    const MapNode northEast{.dx = 2, .dy = 2};
    CHECK(sideOf(at(9), at(4), northEast) == 0);
    CHECK(sideOf(at(4), at(9), northEast) == 1);
    CHECK(sideOf(at(4), at(-4), northEast) == 0); // decided by the signs
    CHECK(sideOf(at(-4), at(4), northEast) == 1);

    const MapNode away{.x = 100, .y = 10, .dx = 2, .dy = 2}; // far from (0, 0), so that x and y are not mixed up
    CHECK(sideOf(at(110), at(15), away) == 0);
    CHECK(sideOf(at(105), at(30), away) == 1);
}

TEST_CASE("Bsp finds the subsector of a point", "[render]") {
    const Bsp bsp(makeNodes());
    CHECK(bsp.subSectorAt(at(5), at(5)) == 0);
    CHECK(bsp.subSectorAt(at(-5), at(5)) == 1);
    CHECK(bsp.subSectorAt(at(-5), at(-5)) == 2);
}

TEST_CASE("Bsp goes from the nearest subsector to the farthest", "[render]") {
    const Bsp bsp(makeNodes());
    CHECK(bsp.nearToFar(at(5), at(5)) == std::vector<std::size_t>{0, 1, 2});
    CHECK(bsp.nearToFar(at(5), at(-5)) == std::vector<std::size_t>{0, 2, 1});
    CHECK(bsp.nearToFar(at(-5), at(-5)) == std::vector<std::size_t>{2, 1, 0});
}

TEST_CASE("Bsp accepts a map with a single subsector and rejects a damaged tree", "[render]") {
    const Bsp single({});
    CHECK(single.subSectorAt(at(5), at(5)) == 0);
    CHECK(single.nearToFar(at(5), at(5)) == std::vector<std::size_t>{0});

    CHECK_THROWS_AS(Bsp({{.children = {0, MapNode::kSubSector}}}), std::runtime_error); // it is its own child
}
