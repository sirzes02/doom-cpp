#include "render/Walls.h"

#include <cstddef>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "render/Graphics.h"
#include "render/View.h"
#include "support/MakeMap.h"
#include "support/MakeTextures.h"
#include "video/Screen.h"
#include "wad/WadFile.h"

using doom::math::Angle;
using doom::math::Fixed;
using doom::math::kAngle180;
using doom::math::kAngle90;
using doom::play::Map;
using doom::render::Graphics;
using doom::render::View;
using doom::testsupport::makePatch;
using doom::testsupport::makeTexture;
using doom::testsupport::makeTextures;
using doom::testsupport::place;
using doom::testsupport::plainFlat;
using doom::video::Screen;
using doom::wad::WadFile;

namespace {

Map twoRooms() {
    return doom::play::loadMap(WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
}

// A patch of 64x128 of a single color
std::string plain(char color) {
    return makePatch(std::vector<std::string>(64, std::string(128, color)));
}

// Plain textures, to know which one is drawn, and two where each pixel is its column or its row
const Graphics& graphics() {
    static const Graphics kGraphics = [] {
        std::vector<std::string> columns;
        columns.reserve(64);
        std::string rows;

        for (int i = 0; i < 64; ++i) {
            columns.emplace_back(128, static_cast<char>(i));
        }

        for (int i = 0; i < 128; ++i) {
            rows += static_cast<char>(i);
        }

        // 8 rows of color 90, a hole of 16 and 8 rows of color 91
        const std::string grating = std::string(8, 90) + std::string(16, '.') + std::string(8, 91);

        return Graphics(
            WadFile(makeTextures({plain(10), plain(20), plain(30), plain(40), makePatch(columns), makePatch({64, rows}),
                                  plain('\xff'), plain(50), makePatch(std::vector<std::string>(64, grating), '.')},
                                 {
                                     makeTexture("FIRST", 64, 128, {place(0)}),
                                     makeTexture("STARTAN3", 64, 128, {place(0)}),
                                     makeTexture("STEP1", 64, 128, {place(1)}),
                                     makeTexture("BROWN1", 64, 128, {place(2)}),
                                     makeTexture("DOOR", 64, 128, {place(3)}),
                                     makeTexture("COLUMNS", 64, 128, {place(4)}),
                                     makeTexture("ROWS", 64, 72, {place(5)}),
                                     makeTexture("LIGHT", 64, 128, {place(6)}),
                                     makeTexture("SKY1", 64, 128, {place(7)}),
                                     makeTexture("GRATING", 64, 32, {place(8)}),
                                 },
                                 {plainFlat("FLOOR4_8", 60), plainFlat("CEIL3_5", 70), plainFlat("NUKAGE1", 80)})));
    }();

    return kGraphics;
}

// What is seen from the first room, in the middle of it or at another x
Screen look(const Map& map, Angle angle, int x = 32) {
    View view;
    view.setCamera({.x = Fixed::fromInt(x), .y = Fixed::fromInt(32), .z = Fixed::fromInt(40), .angle = angle});
    Screen screen;
    doom::render::Walls(view, graphics(), screen).draw(map);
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
    CHECK(pixelAt(west, 160, 0) == 10);
    CHECK(pixelAt(west, 160, 199) == 10);
    CHECK(pixelAt(west, 5, 100) == 10);
    CHECK(pixelAt(west, 315, 100) == 10);
}

TEST_CASE("Walls looks through a two sided line", "[render]") {
    // To the east there is the step and, at 96 units, the wall of the second room. A unit takes 160 / 96 = 1.67 pixels:
    // its ceiling is 32 above the eyes, 53 pixels, and its floor 32 below them
    const Screen east = look(twoRooms(), Angle{});
    CHECK(pixelAt(east, 160, 45) == 50); // the sky
    CHECK(pixelAt(east, 160, 49) == 30);
    CHECK(pixelAt(east, 160, 151) == 30);
    CHECK(pixelAt(east, 160, 155) == 80); // its floor, with light 255
}

TEST_CASE("Walls does not draw walls from behind", "[render]") {
    // Outside, to the west of the first room: its wall is in front, but only the one at the end faces the camera
    CHECK(pixelAt(look(twoRooms(), Angle{}, -64), 160, 100) == 30);
}

TEST_CASE("Walls draws the step and the upper wall between two sectors", "[render]") {
    Map map = twoRooms();
    // The line between the rooms is at 60 units: 160 / 60 = 2.67 pixels each. The floor behind it is 32 under the eyes,
    // 85 pixels, and the ceiling 32 over them
    map.sides[1].topTexture = "DOOR";
    const Screen east = look(map, Angle{}, 4);
    CHECK(pixelAt(east, 160, 14) == 40); // the upper wall ends here
    CHECK(pixelAt(east, 160, 15) == 50);
    CHECK(pixelAt(east, 160, 100) == 30);
    CHECK(pixelAt(east, 160, 185) == 80);
    CHECK(pixelAt(east, 160, 186) == 20); // and here starts the step
}

TEST_CASE("Walls lets the sky go on over a lower one", "[render]") {
    Map map = twoRooms();
    map.sides[1].topTexture = "DOOR";
    map.sectors[0].ceilingPicture = "F_SKY1";
    CHECK(pixelAt(look(map, Angle{}, 4), 160, 5) == 50);
}

TEST_CASE("Walls draws a closed door like a wall", "[render]") {
    Map map = twoRooms();
    map.sides[1].topTexture = "DOOR";
    map.sectors[1].ceilingHeight = Fixed{}; // down to the floor of the first room
    const Screen east = look(map, Angle{});
    CHECK(pixelAt(east, 160, 0) == 40);
    CHECK(pixelAt(east, 160, 199) == 40);
}

TEST_CASE("Walls puts the columns of the texture along the wall", "[render]") {
    Map map = twoRooms();
    map.sides[0].middleTexture = "COLUMNS";
    // The wall goes from south to north, so to the west it goes from left to right: 5 pixels each column
    const Screen west = look(map, kAngle180);
    CHECK(pixelAt(west, 162, 100) == 32);
    CHECK(pixelAt(west, 212, 100) == 42);
    CHECK(pixelAt(west, 112, 100) == 22);

    map.sides[0].textureOffset = Fixed::fromInt(5);
    CHECK(pixelAt(look(map, kAngle180), 162, 100) == 37);
}

TEST_CASE("Walls puts the first row of a texture where the line says", "[render]") {
    Map map = twoRooms();
    map.sides[0].middleTexture = "ROWS";
    map.sectors[0].ceilingHeight = Fixed::fromInt(100);
    // The ceiling is 60 over the eyes
    CHECK(pixelAt(look(map, kAngle180), 160, 102) == 60);
    map.sides[0].rowOffset = Fixed::fromInt(8);
    CHECK(pixelAt(look(map, kAngle180), 160, 102) == 68);

    // From the floor, 40 under the eyes, the texture of 72 gets 32 over them
    map.lines[0].flags = 16; // ML_DONTPEGBOTTOM   (first row of a texture)
    map.sides[0].rowOffset = Fixed{};
    CHECK(pixelAt(look(map, kAngle180), 160, 102) == 32);
}

TEST_CASE("Walls moves the texture of a door with it", "[render]") {
    Map map = twoRooms();
    map.sides[1].topTexture = "ROWS";
    // The door, 32 units away, ends 10 under the eyes. Its last row is there, and at the eyes the one 10 before
    map.sectors[1].ceilingHeight = Fixed::fromInt(30);
    CHECK(pixelAt(look(map, Angle{}), 160, 102) == 62);
    map.lines[1].flags = 8; // ML_DONTPEGTOP      (the door)
    CHECK(pixelAt(look(map, Angle{}), 160, 102) == 88);
}

TEST_CASE("Walls can start the texture of a step at the ceiling", "[render]") {
    Map map = twoRooms();
    map.sides[1].bottomTexture = "ROWS";
    map.sectors[1].floorHeight = Fixed::fromInt(50); // 10 over the eyes
    CHECK(pixelAt(look(map, Angle{}), 160, 102) == 10);
    map.lines[1].flags = 16; // ML_DONTPEGBOTTOM   (the step)
    CHECK(pixelAt(look(map, Angle{}), 160, 102) == 88);
}

TEST_CASE("Walls are darker with less light and farther away", "[render]") {
    Map map = twoRooms();
    map.sides[0].middleTexture = "LIGHT";
    map.sides[3].middleTexture = "LIGHT";
    // Light 6, and 1 more for going from south to north: it starts at the map 32. At 32 units, the lightest: 23 less
    map.sectors[0].lightLevel = 96;
    CHECK(pixelAt(look(map, kAngle180), 160, 100) == 9);
    map.sectors[0].lightLevel = 80;
    CHECK(pixelAt(look(map, kAngle180), 160, 100) == 13);

    // The wall of the other room, at 96 and at 124 units
    map.sectors[1].lightLevel = 128;
    CHECK(pixelAt(look(map, Angle{}), 160, 100) == 11);
    CHECK(pixelAt(look(map, Angle{}, 4), 160, 100) == 14);
}

TEST_CASE("Walls have another light in each direction", "[render]") {
    Map map = twoRooms();
    map.sides[0].middleTexture = "LIGHT";
    map.sectors[0].lightLevel = 96;
    // From west to east, at the north of the room
    map.vertexes[0] = {.x = Fixed{}, .y = Fixed::fromInt(64)};
    map.vertexes[1] = {.x = Fixed::fromInt(64), .y = Fixed::fromInt(64)};
    map.segs[0].angle = Angle{};
    CHECK(pixelAt(look(map, kAngle90), 160, 100) == 17);
    // A bit diagonal
    map.vertexes[1].y = Fixed::fromInt(65);
    CHECK(pixelAt(look(map, kAngle90), 160, 100) == 13);
}

TEST_CASE("Walls draws a grating over what is behind", "[render]") {
    Map map = twoRooms();
    map.sides[1].middleTexture = "GRATING";
    // At 32 units, 5 pixels each. It hangs from the lowest ceiling, 32 over the eyes: its last row is at the eyes
    const Screen hanging = look(map, Angle{});
    CHECK(pixelAt(hanging, 160, 50) == 30); // the hole, with the wall at the end behind
    CHECK(pixelAt(hanging, 160, 70) == 91);
    CHECK(pixelAt(hanging, 160, 99) == 91);
    CHECK(pixelAt(hanging, 160, 102) == 30); // it is not repeated

    // Standing on the highest floor, 32 under the eyes: its first row is at the eyes
    map.lines[1].flags = 16; // ML_DONTPEGBOTTOM
    const Screen standing = look(map, Angle{});
    CHECK(pixelAt(standing, 160, 98) == 30);
    CHECK(pixelAt(standing, 160, 102) == 90);
    CHECK(pixelAt(standing, 160, 145) == 30);

    // A wall that is nearer hides it
    CHECK(pixelAt(look(map, kAngle180), 160, 102) == 10);
}

TEST_CASE("Walls draws no grating in a closed door", "[render]") {
    Map map = twoRooms();
    map.sides[1].topTexture = "DOOR";
    map.sides[1].middleTexture = "GRATING";
    map.sectors[1].ceilingHeight = Fixed{};
    CHECK(pixelAt(look(map, Angle{}), 160, 102) == 40);
}
