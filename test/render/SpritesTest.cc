#include "render/Sprites.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "play/MapObject.h"
#include "render/Graphics.h"
#include "render/View.h"
#include "render/Walls.h"
#include "support/MakeMap.h"
#include "support/MakeTextures.h"
#include "video/Screen.h"
#include "wad/WadFile.h"

using doom::math::Angle;
using doom::math::Fixed;
using doom::math::kAngle180;
using doom::math::kAngle45;
using doom::play::Map;
using doom::play::MapObject;
using doom::render::Graphics;
using doom::testsupport::makePatch;
using doom::testsupport::makeSprite;
using doom::testsupport::makeTexture;
using doom::testsupport::place;
using doom::testsupport::plainFlat;
using doom::video::Screen;
using doom::wad::WadFile;

namespace {

Map twoRooms() {
    return doom::play::loadMap(WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
}

std::string plain(char color) {
    return makePatch(std::vector<std::string>(64, std::string(128, color)));
}

// A sprite of 16x32 with its feet in the middle of its bottom. Its left half has a color and its right half another
std::string halves(char left, char right) {
    std::vector<std::string> columns(8, std::string(32, left));
    columns.insert(columns.end(), 8, std::string(32, right));
    return makeSprite(columns, 8, 32);
}

const Graphics& graphics() {
    static const Graphics kGraphics = [] {
        const std::string grating = std::string(8, 90) + std::string(16, '.') + std::string(8, 91);
        return Graphics(WadFile(doom::testsupport::makeTextures(
            {plain(10), makePatch(std::vector<std::string>(64, grating), '.')},
            {
                makeTexture("FIRST", 64, 128, {place(0)}),
                makeTexture("STARTAN3", 64, 128, {place(0)}),
                makeTexture("STEP1", 64, 128, {place(0)}),
                makeTexture("BROWN1", 64, 128, {place(0)}),
                makeTexture("SKY1", 64, 128, {place(0)}),
                makeTexture("GRATING", 64, 32, {place(1)}),
            },
            {plainFlat("FLOOR4_8", 60), plainFlat("CEIL3_5", 60), plainFlat("FLAT14", 60)},
            {
                {.name = "TROOA1", .patch = halves(100, 101)},
                {.name = "TROOA2A8", .patch = halves(102, 103)},
                {.name = "BAR1A0", .patch = halves(110, 111)},
                {.name = "COLUA0", .patch = halves('\xff', '\xff')},
            })));
    }();
    return kGraphics;
}

// Something in the middle of a room, looking to the west
MapObject objectAt(Map& map, std::string_view sprite, int x, int z) {
    MapObject object;
    object.x = Fixed::fromInt(x);
    object.y = Fixed::fromInt(32);
    object.z = Fixed::fromInt(z);
    object.angle = kAngle180;
    object.sprite = sprite;
    object.sector = &map.sectorAt(object.x, object.y);
    return object;
}

Screen look(Map& map, std::vector<MapObject> objects, int x = 32, Angle angle = Angle{}) {
    doom::render::View view;
    view.setCamera({.x = Fixed::fromInt(x), .y = Fixed::fromInt(32), .z = Fixed::fromInt(40), .angle = angle});

    for (MapObject& object : objects) {
        object.sector->objects.push_back(&object);
    }

    Screen screen;
    doom::render::Walls(view, graphics(), screen).draw(map);

    for (auto& sector : map.sectors) {
        sector.objects.clear();
    }

    return screen;
}

int pixelAt(const Screen& screen, int x, int y) {
    return screen.pixels()[(static_cast<std::size_t>(y) * Screen::kWidth) + static_cast<std::size_t>(x)];
}

} // namespace

TEST_CASE("Sprites draws a thing with the size of its distance", "[render]") {
    Map map = twoRooms();
    // At 64 units, 2.5 pixels each: 40 columns. From 32 under the eyes, 80 pixels, to the height of the eyes
    const Screen screen = look(map, {objectAt(map, "TROO", 96, 8)});
    CHECK(pixelAt(screen, 139, 150) != 100);
    CHECK(pixelAt(screen, 140, 150) == 100);
    CHECK(pixelAt(screen, 159, 150) == 100);
    CHECK(pixelAt(screen, 162, 150) == 101);
    CHECK(pixelAt(screen, 179, 150) == 101);
    CHECK(pixelAt(screen, 180, 150) != 101);
    CHECK(pixelAt(screen, 150, 99) != 100);
    CHECK(pixelAt(screen, 150, 100) == 100);
    CHECK(pixelAt(screen, 150, 179) == 100);
    CHECK(pixelAt(screen, 150, 182) != 100);

    // Behind the camera
    CHECK(pixelAt(look(map, {objectAt(map, "TROO", 16, 0)}), 150, 150) != 100);
}

TEST_CASE("Sprites draws the side that is seen", "[render]") {
    Map map = twoRooms();
    MapObject imp = objectAt(map, "TROO", 96, 8);
    imp.angle = kAngle180 - kAngle45;
    const Screen right = look(map, {imp});
    CHECK(pixelAt(right, 150, 150) == 102);
    CHECK(pixelAt(right, 170, 150) == 103);

    // The opposite one is the same picture, flipped
    imp.angle = kAngle180 + kAngle45;
    const Screen left = look(map, {imp});
    CHECK(pixelAt(left, 140, 150) == 103);
    CHECK(pixelAt(left, 170, 150) == 102);
}

TEST_CASE("Sprites draws the nearest thing over the others", "[render]") {
    Map map = twoRooms();
    const MapObject far = objectAt(map, "TROO", 112, 8);
    const MapObject near = objectAt(map, "BAR1", 96, 8);
    CHECK(pixelAt(look(map, {far, near}), 150, 150) == 110);
    CHECK(pixelAt(look(map, {near, far}), 150, 150) == 110);
}

TEST_CASE("Sprites hides the low part of a thing behind a step", "[render]") {
    Map map = twoRooms();
    // From the second room, the edge of its floor is 10 under the eyes at 32 units: 50 pixels
    map.sectors[1].floorHeight = Fixed::fromInt(30);
    const Screen screen = look(map, {objectAt(map, "BAR1", 32, 0)}, 96, kAngle180);
    CHECK(pixelAt(screen, 150, 119) != 110);
    CHECK(pixelAt(screen, 150, 121) == 110);
    CHECK(pixelAt(screen, 150, 149) == 110);
    CHECK(pixelAt(screen, 150, 152) == 60); // the floor

    // Over it, nothing is hidden
    CHECK(pixelAt(look(map, {objectAt(map, "BAR1", 32, 30)}, 96, kAngle180), 150, 120) == 110);
}

TEST_CASE("Sprites hides the high part of a thing behind a lower ceiling", "[render]") {
    Map map = twoRooms();
    // From the second room, the edge of its ceiling is 10 over the eyes at 32 units: 50 pixels
    map.sectors[1].ceilingHeight = Fixed::fromInt(50);
    const Screen screen = look(map, {objectAt(map, "BAR1", 32, 40)}, 96, kAngle180);
    CHECK(pixelAt(screen, 150, 48) != 110);
    CHECK(pixelAt(screen, 150, 52) == 110);
}

TEST_CASE("Sprites hides a thing behind a wall", "[render]") {
    Map map = twoRooms();
    map.sectors[1].ceilingHeight = Fixed{}; // a closed door
    map.sides[1].topTexture = "BROWN1";
    CHECK(pixelAt(look(map, {objectAt(map, "BAR1", 96, 0)}), 150, 170) == 10);
}

TEST_CASE("Sprites go before or after a grating", "[render]") {
    Map map = twoRooms();
    map.sides[1].middleTexture = "GRATING";
    map.lines[1].flags = 16; // ML_DONTPEGBOTTOM
    // Its first 8 rows go from 100 to 140, and then there is the hole
    const Screen behind = look(map, {objectAt(map, "BAR1", 96, 8)});
    CHECK(pixelAt(behind, 150, 130) == 90);
    CHECK(pixelAt(behind, 150, 150) == 110);

    const Screen before = look(map, {objectAt(map, "BAR1", 56, 8)});
    CHECK(pixelAt(before, 150, 130) == 110);
    CHECK(pixelAt(before, 20, 130) == 90);
}

TEST_CASE("Sprites have the light of their sector, unless they shine", "[render]") {
    Map map = twoRooms();
    map.sectors[1].lightLevel = 128;
    MapObject lamp = objectAt(map, "COLU", 96, 8);
    CHECK(pixelAt(look(map, {lamp}), 150, 150) == 8); // it starts at the map 28, 20 less for its scale of 2.5
    lamp.isBright = true;
    CHECK(pixelAt(look(map, {lamp}), 150, 150) == 0);
}

TEST_CASE("Sprites only has the things of the sectors that may be seen", "[render]") {
    Map map = twoRooms();
    // Looking to the north from the first room, the second one is at the right. Something at its edge could be seen
    MapObject barrel = objectAt(map, "BAR1", 65, 8);
    barrel.y = Fixed::fromInt(60);
    REQUIRE(barrel.sector == &map.sectors[1]);
    CHECK(pixelAt(look(map, {barrel}, 32, doom::math::kAngle90), 310, 110) != 110);
    barrel.sector = &map.sectors.front();
    CHECK(pixelAt(look(map, {barrel}, 32, doom::math::kAngle90), 310, 110) == 110);
}
