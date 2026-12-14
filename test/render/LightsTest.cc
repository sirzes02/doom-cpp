#include "render/Lights.h"

#include <stdexcept>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "support/MakeTextures.h"
#include "support/MakeWad.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::render::Lights;
using doom::testsupport::makeColorMap;
using doom::testsupport::makeWad;
using doom::wad::WadFile;

namespace {

// The number of the map used: 0 is the lightest
int mapOf(const Lights& lights, int light, Fixed scale) {
    return lights.forWall(light, scale)[255];
}

} // namespace

TEST_CASE("Lights get darker with the light of the sector and the distance", "[render]") {
    const Lights lights(WadFile(makeWad({{"COLORMAP", makeColorMap()}})));
    CHECK(lights.forWall(0, Fixed{})[7] == 7);

    CHECK(mapOf(lights, 15, Fixed{}) == 0);
    CHECK(mapOf(lights, 12, Fixed{}) == 12);
    CHECK(mapOf(lights, 12, Fixed::fromInt(1)) == 4); // 16 steps
    CHECK(mapOf(lights, 12, Fixed::fromInt(2)) == 0);

    // The closest is 47 steps: 23 maps
    CHECK(mapOf(lights, 8, Fixed::fromInt(3)) == 5);
    CHECK(mapOf(lights, 8, Fixed::fromInt(64)) == 5);

    CHECK(mapOf(lights, 0, Fixed{}) == 31);
    CHECK(mapOf(lights, -1, Fixed{}) == 31);
    CHECK(mapOf(lights, 16, Fixed{}) == 0);
}

TEST_CASE("Lights needs its lump", "[render]") {
    CHECK_THROWS_AS(Lights(WadFile(makeWad({}))), std::runtime_error);
    CHECK_THROWS_AS(Lights(WadFile(makeWad({{"COLORMAP", "short"}}))), std::out_of_range);
}

TEST_CASE("Lights get darker on a floor that is farther away", "[render]") {
    const Lights lights(WadFile(makeWad({{"COLORMAP", makeColorMap()}})));
    const auto mapAt = [&](int distance) { return lights.forFloor(8, Fixed::fromInt(distance))[255]; };
    CHECK(mapAt(0) == 0);
    CHECK(mapAt(100) == 17); // up to 112 units: a scale of 160 / 112, 22 steps
    CHECK(mapAt(111) == 17);
    CHECK(mapAt(112) == 18); // up to 128
    CHECK(mapAt(3000) == 28);
    CHECK(mapAt(-1) == 28); // one that did not fit
    CHECK(lights.full()[255] == 0);
}
