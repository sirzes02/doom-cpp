#include "play/Doors.h"

#include <cstddef>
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
#include "play/Player.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::DoorKind;
using doom::play::DoorSpeed;
using doom::play::KeyColor;
using doom::play::Level;
using doom::play::Map;
using doom::play::MapObject;
using doom::play::ObjectKind;

namespace {

// The second room is a closed door with its floor at 8. The ceiling of the first one is at 128, so it opens until 124
Map doorMap(int lineSpecial) {
    Map map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.sectors[1].ceilingHeight = map.sectors[1].floorHeight;
    map.lines[1].special = lineSpecial;
    return map;
}

void use(Level& level) {
    doom::play::useDoor(level, level.map.lines[1], *level.player().object);
}

void update(Level& level, int tics) {
    for (int tic = 0; tic < tics; ++tic) {
        level.update();
    }
}

Fixed ceiling(const Level& level) {
    return level.map.sectors[1].ceilingHeight;
}

} // namespace

TEST_CASE("A door opens, waits and closes", "[play]") {
    Level level(doorMap(1));
    use(level);
    update(level, 1);
    CHECK(ceiling(level) == Fixed::fromInt(10));
    update(level, 57);
    CHECK(ceiling(level) == Fixed::fromInt(124));
    update(level, 1); // now it knows that it has arrived
    update(level, 150);
    CHECK(ceiling(level) == Fixed::fromInt(124));
    update(level, 1);
    CHECK(ceiling(level) == Fixed::fromInt(122));
    update(level, 57);
    CHECK(ceiling(level) == Fixed::fromInt(8));
    CHECK(level.map.sectors[1].mover != nullptr);
    update(level, 1);
    CHECK(level.map.sectors[1].mover == nullptr);
}

TEST_CASE("A door turns back when it is used again", "[play]") {
    Level level(doorMap(1));
    use(level);
    update(level, 10);
    use(level);
    update(level, 1);
    CHECK(ceiling(level) == Fixed::fromInt(26));
    // A monster can open it, but not close it
    const MapObject imp =
        doom::play::spawn(ObjectKind::Troop, level.map, Fixed::fromInt(32), Fixed::fromInt(32), level.random);
    for (int i = 0; i < 2; ++i) {
        doom::play::useDoor(level, level.map.lines[1], imp);
    }
    update(level, 1);
    CHECK(ceiling(level) == Fixed::fromInt(28));
}

TEST_CASE("Some doors stay open", "[play]") {
    Level level(doorMap(31));
    use(level);
    CHECK(level.map.lines[1].special == 0);
    update(level, 300);
    CHECK(ceiling(level) == Fixed::fromInt(124));
    CHECK(level.map.sectors[1].mover == nullptr);
}

TEST_CASE("Some doors are 4 times faster", "[play]") {
    Level level(doorMap(117));
    use(level);
    update(level, 1);
    CHECK(ceiling(level) == Fixed::fromInt(16));
}

TEST_CASE("Some doors need a key", "[play]") {
    const auto [special, color, other] =
        GENERATE(std::tuple(26, KeyColor::Blue, KeyColor::Red), std::tuple(27, KeyColor::Yellow, KeyColor::Blue),
                 std::tuple(28, KeyColor::Red, KeyColor::Yellow), std::tuple(32, KeyColor::Blue, KeyColor::Red),
                 std::tuple(33, KeyColor::Red, KeyColor::Yellow), std::tuple(34, KeyColor::Yellow, KeyColor::Blue));
    Level level(doorMap(special));
    level.player().cards.at(static_cast<std::size_t>(other)) = true;
    use(level);
    CHECK(level.map.sectors[1].mover == nullptr);
    level.player().skulls.at(static_cast<std::size_t>(color)) = true;
    use(level);
    CHECK(level.map.sectors[1].mover != nullptr);
}

TEST_CASE("A door opens again if there is someone under it", "[play]") {
    Level level(doorMap(1));
    use(level);
    update(level, 100);
    const MapObject& imp = level.add(
        doom::play::spawn(ObjectKind::Troop, level.map, Fixed::fromInt(96), Fixed::fromInt(32), level.random));
    update(level, 59 + 150 - 100 + 30); // it closes 2 in each tic, and the imp measures 56
    CHECK(ceiling(level) == Fixed::fromInt(64));
    update(level, 2); // the first one finds it
    CHECK(ceiling(level) == Fixed::fromInt(66));
    CHECK(imp.ceilingZ == Fixed::fromInt(66));
    CHECK(imp.z == Fixed::fromInt(8));
}

TEST_CASE("Some doors have a clock", "[play]") {
    SECTION("closes after 30 seconds") {
        Map map = doorMap(0);
        map.sectors[1].ceilingHeight = Fixed::fromInt(72);
        map.sectors[1].special = 10;
        Level level(std::move(map));
        CHECK(level.map.sectors[1].special == 0);
        update(level, 30 * 35);
        CHECK(ceiling(level) == Fixed::fromInt(72));
        update(level, 40);
        CHECK(ceiling(level) == Fixed::fromInt(8));
    }
    SECTION("opens after 5 minutes") {
        Map map = doorMap(0);
        map.sectors[1].special = 14;
        Level level(std::move(map));
        update(level, 5 * 60 * 35);
        CHECK(ceiling(level) == Fixed::fromInt(8));
        update(level, 59);
        CHECK(ceiling(level) == Fixed::fromInt(124));
        update(level, 250); // and it closes again
        CHECK(ceiling(level) == Fixed::fromInt(8));
    }
}

TEST_CASE("A door that only closes insists", "[play]") {
    Map map = doorMap(0);
    map.sectors[1].ceilingHeight = Fixed::fromInt(72);
    Level level(std::move(map));
    auto& line = level.map.lines[1];
    line.tag = level.map.sectors[1].tag;
    MapObject& imp = level.add(
        doom::play::spawn(ObjectKind::Troop, level.map, Fixed::fromInt(96), Fixed::fromInt(32), level.random));
    REQUIRE(doom::play::moveDoors(level, line, DoorKind::Close, DoorSpeed::Normal));
    CHECK_FALSE(doom::play::moveDoors(level, line, DoorKind::Open, DoorSpeed::Normal)); // it is already moving
    update(level, 100);
    CHECK(ceiling(level) == Fixed::fromInt(64));
    doom::play::takeFromMap(level.map, imp);
    update(level, 29);
    CHECK(ceiling(level) == Fixed::fromInt(8));
    CHECK(level.map.sectors[1].mover == nullptr);
}

TEST_CASE("A door closes for 30 seconds", "[play]") {
    Map map = doorMap(0);
    map.sectors[1].ceilingHeight = Fixed::fromInt(28);
    Level level(std::move(map));
    auto& line = level.map.lines[1];
    line.tag = level.map.sectors[1].tag;
    REQUIRE(doom::play::moveDoors(level, line, DoorKind::CloseThenOpen, DoorSpeed::Normal));
    update(level, 11 + (30 * 35));
    CHECK(ceiling(level) == Fixed::fromInt(8));
    update(level, 11); // and it goes back to where it was
    CHECK(ceiling(level) == Fixed::fromInt(28));
    CHECK(level.map.sectors[1].mover == nullptr);
}
