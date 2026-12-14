#include "play/Use.h"

#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::Level;
using doom::play::Map;

namespace {

// The second room is a closed door, and the player looks at it from the first one, at 32 units
Map doorMap() {
    Map map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.sectors[1].ceilingHeight = map.sectors[1].floorHeight;
    map.lines[1].special = 1;
    map.things[0].angle = 0;
    return map;
}

bool isMoving(const Level& level) {
    return level.map.sectors[1].mover != nullptr;
}

} // namespace

TEST_CASE("use opens the door that is in front", "[play]") {
    Level level(doorMap());
    doom::play::use(level, *level.player().object);
    CHECK(isMoving(level));
}

TEST_CASE("use does nothing without a door in front", "[play]") {
    Level level(doorMap());
    auto& body = *level.player().object;

    SECTION("looking at another place") {
        body.angle = doom::math::kAngle90;
    }
    SECTION("too far") {
        body.x = Fixed::fromInt(-1);
    }
    SECTION("from its back") {
        std::swap(level.map.lines[1].start, level.map.lines[1].end);
    }
    SECTION("something else") {
        level.map.lines[1].special = 11;
    }
    doom::play::use(level, body);
    CHECK_FALSE(isMoving(level));
}

TEST_CASE("use goes through the open lines, but not the closed ones", "[play]") {
    Level level(doorMap());
    auto& lines = level.map.lines;
    lines[1].special = 0;
    lines[2].special = 1;
    lines[2].back = lines[2].front;
    auto& body = *level.player().object;
    body.x = Fixed::fromInt(63);
    body.y = Fixed::fromInt(32);
    level.map.vertexes[4].x = Fixed::fromInt(100);
    level.map.vertexes[5].x = Fixed::fromInt(100);

    doom::play::use(level, body);
    CHECK_FALSE(isMoving(level));
    level.map.sectors[1].ceilingHeight = Fixed::fromInt(9);
    doom::play::use(level, body);
    CHECK(isMoving(level));
}

TEST_CASE("The player uses something once each time the key goes down", "[play]") {
    Level level(doorMap());
    const auto& ceiling = level.map.sectors[1].ceilingHeight;
    level.player().command.use = true;
    level.update(); // it was down from before the level
    CHECK_FALSE(isMoving(level));
    level.player().command.use = false;
    level.update();
    level.player().command.use = true;
    for (int tic = 0; tic < 10; ++tic) {
        level.update();
    }
    CHECK(ceiling == Fixed::fromInt(8 + 20)); // it has not turned back
    level.player().command.use = false;
    level.update();
    level.player().command.use = true;
    level.update();
    CHECK(ceiling == Fixed::fromInt(28)); // up, and down again
}
