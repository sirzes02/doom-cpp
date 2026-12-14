#include "play/Slide.h"

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/InfoIds.h"
#include "play/Level.h"
#include "play/MapLoader.h"
#include "play/MapObject.h"
#include "play/Movement.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::Level;
using doom::play::MapObject;

namespace {

// Two rooms of 64x64, and the player in the first one
Level makeLevel() {
    return Level(doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1"));
}

MapObject& putPlayer(Level& level, int x, int y) {
    MapObject& body = *level.player().object;
    REQUIRE(doom::play::tryMove(level.map, body, Fixed::fromInt(x), Fixed::fromInt(y)));
    return body;
}

void push(MapObject& body, int x, int y) {
    body.momentumX = Fixed::fromInt(x);
    body.momentumY = Fixed::fromInt(y);
}

} // namespace

TEST_CASE("slide goes up to the wall and along it", "[play]") {
    Level level = makeLevel();
    MapObject& body = putPlayer(level, 24, 32); // its side is at 8 from the wall
    push(body, -16, 8);
    doom::play::slide(level.map, body);
    // It gets almost to the wall, and only keeps what goes to the north, the half that was left
    CHECK(body.x > Fixed::fromInt(16));
    CHECK(body.x < Fixed::fromInt(17));
    CHECK(body.y > Fixed::fromInt(39));
    CHECK(body.y < Fixed::fromInt(40));
    CHECK(body.momentumX == Fixed{});
    CHECK(body.momentumY == Fixed::fromInt(4));
}

TEST_CASE("slide follows a wall in diagonal", "[play]") {
    Level level = makeLevel();
    level.map.vertexes[1].x = Fixed::fromInt(64); // the wall goes from (0, 0) to (64, 64)
    MapObject& body = putPlayer(level, 44, 10);
    push(body, 0, 10);
    for (int i = 0; i < 2; ++i) {
        doom::play::slide(level.map, body);
    }
    // To the north east, as the wall
    CHECK(body.momentumX > Fixed{});
    CHECK(absolute(body.momentumX - body.momentumY) < Fixed::fromRaw(0x100));
    CHECK(body.x > Fixed::fromInt(44));

    // And to the south west
    push(body, -10, 0);
    doom::play::slide(level.map, body);
    CHECK(body.momentumX < Fixed{});
    CHECK(absolute(body.momentumX - body.momentumY) < Fixed::fromRaw(0x100));
}

TEST_CASE("slide stops at a step that is too high", "[play]") {
    Level level = makeLevel();
    MapObject& body = putPlayer(level, 44, 32);
    level.map.sectors[1].floorHeight = Fixed::fromInt(25);
    push(body, 8, 4);
    doom::play::slide(level.map, body);
    CHECK(body.x < Fixed::fromInt(48));
    CHECK(body.y > Fixed::fromInt(35));
    CHECK(body.momentumX == Fixed{});
}

TEST_CASE("slide goes around a thing", "[play]") {
    Level level = makeLevel();
    MapObject& body = putPlayer(level, 20, 20);
    level.add(doom::play::spawn(doom::play::ObjectKind::Barrel, level.map, Fixed::fromInt(48), Fixed::fromInt(20),
                                level.random));
    push(body, 4, 4);
    doom::play::slide(level.map, body);
    // There is no wall to follow: only to the north
    CHECK(body.x == Fixed::fromInt(20));
    CHECK(body.y == Fixed::fromInt(24));
}
