#include "play/MapObject.h"

#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Random.h"
#include "play/Info.h"
#include "play/InfoIds.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::math::Random;
using doom::play::Level;
using doom::play::Map;
using doom::play::MapObject;
using doom::play::ObjectKind;
using doom::play::State;
using doom::play::StateId;

namespace {

Map twoRooms() {
    return doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
}

} // namespace

TEST_CASE("spawnObjects puts the things on the floor", "[play]") {
    Map map = twoRooms();
    map.things = {
        {.x = 32, .y = 16, .angle = 90, .type = 1, .options = 7},        // the player
        {.x = 32, .y = 16, .angle = 90, .type = 2, .options = 7},        // the second one is not playing
        {.x = 96, .y = 32, .angle = 100, .type = 2028, .options = 7},    // a lamp in the second room
        {.x = 32, .y = 32, .angle = 0, .type = 15, .options = 2},        // a dead player
        {.x = 32, .y = 32, .angle = 0, .type = 2035, .options = 5},      // not in the medium skill
        {.x = 32, .y = 32, .angle = 0, .type = 2035, .options = 7 + 16}, // only with several players
        {.x = 32, .y = 32, .angle = 0, .type = 11, .options = 7},        // a place of a deathmatch
    };

    Random random;
    const auto objects = doom::play::spawnObjects(map, random);
    REQUIRE(objects.size() == 3);
    CHECK(objects[0].kind == ObjectKind::Player);
    CHECK(objects[1].x == Fixed::fromInt(96));
    CHECK(objects[1].y == Fixed::fromInt(32));
    CHECK(objects[1].z == Fixed::fromInt(8));
    CHECK(objects[1].angle == doom::math::kAngle90);
    CHECK(objects[1].sprite == "COLU");
    CHECK(objects[1].frame == 0);
    CHECK(objects[1].isBright);
    CHECK(objects[1].sector == &map.sectors[1]);
    CHECK(objects[2].frame == 13); // N
    CHECK_FALSE(objects[2].isBright);

    map.things = {{.x = 32, .y = 32, .angle = 0, .type = 9999, .options = 7}};
    CHECK_THROWS_AS(doom::play::spawnObjects(map, random), std::runtime_error);
}

TEST_CASE("spawnObjects starts each animation at another moment", "[play]") {
    Map map = twoRooms();
    map.things = {
        {.x = 32, .y = 32, .angle = 0, .type = 3001, .options = 7},
        {.x = 32, .y = 32, .angle = 0, .type = 3001, .options = 7},
    };

    // The random table starts with 8, 109, 220 and 222. Each imp takes one, and then another for its 10 tics
    Random random;
    const auto objects = doom::play::spawnObjects(map, random);
    REQUIRE(objects.size() == 2);
    CHECK(objects[0].tics == 1 + (109 % 10));
    CHECK(objects[1].tics == 1 + (222 % 10));
    CHECK(random.next() == 241);
}

TEST_CASE("spawn hangs some things from the ceiling", "[play]") {
    const Map map = twoRooms();
    Random random;
    // A body of 68 units, in a room of 128
    const auto body = doom::play::spawn(ObjectKind::Misc51, map, Fixed::fromInt(32), Fixed::fromInt(32), random);
    CHECK(body.z == Fixed::fromInt(128 - 68));
}

TEST_CASE("update goes through the states", "[play]") {
    Level level(twoRooms());
    Random random;
    std::vector<MapObject> objects = {
        doom::play::spawn(ObjectKind::Troop, level.map, Fixed::fromInt(32), Fixed::fromInt(32), random),
        doom::play::spawn(ObjectKind::Puff, level.map, Fixed::fromInt(32), Fixed::fromInt(32), random),
        doom::play::spawn(ObjectKind::Misc31, level.map, Fixed::fromInt(32), Fixed::fromInt(32), random),
    };
    const auto updateTimes = [&](int times) {
        for (int i = 0; i < times; ++i) {
            std::erase_if(objects, [&](MapObject& object) { return !doom::play::update(level, object); });
        }
    };

    updateTimes(9);
    CHECK(objects[0].state == StateId::TrooStnd);
    updateTimes(1);
    CHECK(objects[0].state == StateId::TrooStnd2);
    CHECK(objects[0].frame == 1);
    CHECK(objects[0].tics == 10);

    // The smoke of a shot has 4 states of 4 tics and then goes away. What never changes is still there
    updateTimes(5);
    CHECK(objects.size() == 3);
    updateTimes(1);
    REQUIRE(objects.size() == 2);
    CHECK(objects[1].kind == ObjectKind::Misc31);
    CHECK(objects[1].tics == State::kForever);
}

TEST_CASE("setState goes on while the states last nothing", "[play]") {
    MapObject object;
    // Lightdone lasts 0 tics and has nothing after it
    CHECK_FALSE(doom::play::setState(object, StateId::Lightdone));
    CHECK(doom::play::setState(object, StateId::PossStnd));
    CHECK(object.sprite == "POSS");
}

TEST_CASE("putInMap tells the sector and the block that they have a thing", "[play]") {
    Map map = twoRooms();
    Random random;
    MapObject imp = doom::play::spawn(ObjectKind::Troop, map, Fixed::fromInt(96), Fixed::fromInt(32), random);
    MapObject smoke = doom::play::spawn(ObjectKind::Puff, map, Fixed::fromInt(96), Fixed::fromInt(32), random);

    doom::play::putInMap(map, imp);
    doom::play::putInMap(map, smoke);
    CHECK(map.sectors[0].objects.empty());
    CHECK(map.sectors[1].objects == std::vector<MapObject*>{&imp, &smoke});
    REQUIRE(map.blockMap.objectsAt(0, 0).size() == 1); // nothing hits the smoke
    CHECK(map.blockMap.objectsAt(0, 0)[0] == &imp);
    CHECK(map.blockMap.objectsAt(1, 0).empty());
    CHECK(map.blockMap.objectsAt(2, 0).empty());

    doom::play::takeFromMap(map, imp);
    CHECK(map.sectors[1].objects == std::vector<MapObject*>{&smoke});
    CHECK(map.blockMap.objectsAt(0, 0).empty());
}
