#include "play/Specials.h"

#include <tuple>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "math/Fixed.h"
#include "play/InfoIds.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "play/MapObject.h"
#include "play/Movement.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::Level;
using doom::play::Map;
using doom::play::MapObject;
using doom::play::ObjectKind;

namespace {

// The line between the two rooms moves the second one, which can be a door: from 72
Map lineMap(int special) {
    Map map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.lines[1].special = special;
    map.lines[1].tag = map.sectors[1].tag;
    return map;
}

bool moveTo(Level& level, MapObject& object, int x) {
    return doom::play::tryMove(level, object, Fixed::fromInt(x), Fixed::fromInt(32));
}

// If the line moves the door when a new thing crosses it
bool isOpenedBy(int special, ObjectKind kind) {
    Level level(lineMap(special));
    doom::play::takeFromMap(level.map, *level.player().object);
    MapObject& object =
        level.add(doom::play::spawn(kind, level.map, Fixed::fromInt(32), Fixed::fromInt(32), level.random));
    moveTo(level, object, 70);
    return level.map.sectors[1].mover != nullptr;
}

} // namespace

TEST_CASE("A wall with the special 48 moves one column in each tic", "[play]") {
    Map map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.things.clear();
    map.lines[2].special = 48;
    Level level(std::move(map));
    REQUIRE(level.scrollingSides.size() == 1);

    const auto& moving = level.map.sides[3]; // its texture starts at 16
    const auto& still = level.map.sides[0];
    level.update();
    CHECK(moving.textureOffset == Fixed::fromInt(17));
    CHECK(still.textureOffset == Fixed{});

    // It never gets too large
    for (int i = 0; i < 1024; ++i) {
        level.update();
    }
    CHECK(moving.textureOffset == Fixed::fromInt(17));
    CHECK(level.tic == 1025);
}

TEST_CASE("Some lines move a door when they are crossed", "[play]") {
    // What they do in a tic, and if they work again
    const auto [special, height, isRepeated] = GENERATE(
        std::tuple(2, 74, false), std::tuple(86, 74, true), std::tuple(3, 70, false), std::tuple(75, 70, true),
        std::tuple(4, 74, false), std::tuple(90, 74, true), std::tuple(16, 70, false), std::tuple(76, 70, true),
        std::tuple(108, 80, false), std::tuple(105, 80, true), std::tuple(109, 80, false), std::tuple(106, 80, true),
        std::tuple(110, 64, false), std::tuple(107, 64, true));
    Level level(lineMap(special));
    MapObject& body = *level.player().object;
    auto& sector = level.map.sectors[1];

    // With a foot over it, it has not crossed yet
    REQUIRE(moveTo(level, body, 60));
    CHECK(sector.mover == nullptr);
    REQUIRE(moveTo(level, body, 65));
    REQUIRE(sector.mover != nullptr);
    CHECK((level.map.lines[1].special != 0) == isRepeated);
    level.update();
    CHECK(sector.ceilingHeight == Fixed::fromInt(height));
}

TEST_CASE("The monsters do not cross all the lines", "[play]") {
    CHECK(isOpenedBy(4, ObjectKind::Troop));
    CHECK_FALSE(isOpenedBy(2, ObjectKind::Troop));
    CHECK_FALSE(isOpenedBy(4, ObjectKind::Troopshot));
}
