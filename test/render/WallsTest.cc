#include "render/Walls.h"

#include <cstddef>

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "render/View.h"
#include "support/MakeMap.h"
#include "video/Screen.h"
#include "wad/WadFile.h"

using doom::math::Angle;
using doom::math::Fixed;
using doom::math::kAngle180;
using doom::play::Map;
using doom::render::View;
using doom::video::Screen;

namespace {

Map twoRooms() {
    return doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
}

// What is seen from the middle of the first room
Screen look(const Map& map, Angle angle) {
    View view;
    view.setCamera({.x = Fixed::fromInt(32), .y = Fixed::fromInt(32), .z = Fixed::fromInt(40), .angle = angle});
    Screen screen;
    doom::render::Walls(view, screen).draw(map);
    return screen;
}

int pixelAt(const Screen& screen, int x, int y) {
    return screen.pixels()[(static_cast<std::size_t>(y) * Screen::kWidth) + static_cast<std::size_t>(x)];
}

} // namespace

TEST_CASE("Walls draws a wall as tall as its distance says", "[render]") {
    const Map map = twoRooms();
    // The west wall is at 32 units and 64 wide, so it fills the 90 degrees of the view. A unit takes 160 / 32 = 5
    // pixels. The ceiling, 88 above the eyes, is out of the screen. The floor, 40 below them, is too: 200 pixels
    const Screen west = look(map, kAngle180);
    CHECK(pixelAt(west, 160, 0) == 88); // light 160, and one step lighter for going from south to north
    CHECK(pixelAt(west, 160, 199) == 88);
    CHECK(pixelAt(west, 5, 100) == 88);
    CHECK(pixelAt(west, 315, 100) == 88);
}

TEST_CASE("Walls looks through a two sided line", "[render]") {
    // To the east there is the step and, at 96 units, the wall of the second room. A unit takes 160 / 96 = 1.67 pixels:
    // its ceiling is 32 above the eyes, 53 pixels, and its floor 32 below them
    const Screen east = look(twoRooms(), Angle{});
    CHECK(pixelAt(east, 160, 45) == 5);
    CHECK(pixelAt(east, 160, 49) == 80);
    CHECK(pixelAt(east, 160, 151) == 80);
    CHECK(pixelAt(east, 160, 155) == 76);
}

TEST_CASE("Walls does not draw walls from behind", "[render]") {
    // Outside, to the west of the first room: its wall is in front, but only the one at the end faces the camera
    View view;
    view.setCamera({.x = Fixed::fromInt(-64), .y = Fixed::fromInt(32), .z = Fixed::fromInt(40), .angle = Angle{}});
    Screen screen;
    doom::render::Walls(view, screen).draw(twoRooms());
    CHECK(pixelAt(screen, 160, 100) == 80);
}

TEST_CASE("Walls draws a closed door like a wall", "[render]") {
    Map map = twoRooms();
    map.sectors[1].ceilingHeight = Fixed{}; // down to the floor of the first room
    const Screen east = look(map, Angle{});
    CHECK(pixelAt(east, 160, 100) == 88); // the light of the first room
}
