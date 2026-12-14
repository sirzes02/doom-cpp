#include "play/MapObject.h"

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;

TEST_CASE("spawnObjects puts the things on the floor", "[play]") {
    auto map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.things = {
        {.x = 32, .y = 16, .angle = 90, .type = 1, .options = 7},        // the player is not one of them
        {.x = 96, .y = 32, .angle = 100, .type = 2028, .options = 7},    // a lamp in the second room
        {.x = 32, .y = 32, .angle = 0, .type = 15, .options = 2},        // a dead player
        {.x = 32, .y = 32, .angle = 0, .type = 2035, .options = 5},      // not in the medium skill
        {.x = 32, .y = 32, .angle = 0, .type = 2035, .options = 7 + 16}, // only with several players
        {.x = 32, .y = 32, .angle = 0, .type = 9999, .options = 7},      // unknown
    };

    const auto objects = doom::play::spawnObjects(map);
    REQUIRE(objects.size() == 2);
    CHECK(objects[0].x == Fixed::fromInt(96));
    CHECK(objects[0].y == Fixed::fromInt(32));
    CHECK(objects[0].z == Fixed::fromInt(8));
    CHECK(objects[0].angle == doom::math::kAngle90);
    CHECK(objects[0].sprite == "COLU");
    CHECK(objects[0].frame == 0);
    CHECK(objects[0].isBright);
    CHECK(objects[0].sector == &map.sectors[1]);
    CHECK(objects[1].frame == 13); // N
    CHECK_FALSE(objects[1].isBright);
}
