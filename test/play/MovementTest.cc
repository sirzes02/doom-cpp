#include "play/Movement.h"

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "math/Random.h"
#include "play/Info.h"
#include "play/InfoIds.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "play/MapObject.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::Line;
using doom::play::Map;
using doom::play::MapObject;
using doom::play::ObjectKind;

namespace {

// Two rooms of 64x64. The floor of the second one is 8 units higher, and its ceiling is at 72
Map twoRooms() {
    return doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
}

MapObject put(const Map& map, ObjectKind kind, int x = 32) {
    doom::math::Random random;
    return doom::play::spawn(kind, map, Fixed::fromInt(x), Fixed::fromInt(32), random);
}

bool moveTo(const Map& map, MapObject& object, int x) {
    return doom::play::tryMove(map, object, Fixed::fromInt(x), Fixed::fromInt(32));
}

} // namespace

TEST_CASE("A wall stops the player at its radius", "[play]") {
    const Map map = twoRooms();
    MapObject player = put(map, ObjectKind::Player);
    CHECK(moveTo(map, player, 16));
    CHECK_FALSE(moveTo(map, player, 15));
    CHECK(player.x == Fixed::fromInt(16));

    player.flags |= doom::play::flags::kNoClip;
    CHECK(moveTo(map, player, 15));
}

TEST_CASE("The player goes up a step", "[play]") {
    Map map = twoRooms();
    MapObject player = put(map, ObjectKind::Player);

    // With a foot on it, the floor is already the high one
    CHECK(moveTo(map, player, 49));
    CHECK(player.sector == map.sectors.data());
    CHECK(player.floorZ == Fixed::fromInt(8));
    CHECK(player.ceilingZ == Fixed::fromInt(72));
    CHECK(moveTo(map, player, 96));
    CHECK(player.sector == &map.sectors[1]);

    map.sectors[1].floorHeight = Fixed::fromInt(24);
    map.sectors[1].ceilingHeight = Fixed::fromInt(128);
    player = put(map, ObjectKind::Player);
    CHECK(moveTo(map, player, 49));
    map.sectors[1].floorHeight = Fixed::fromInt(25);
    player = put(map, ObjectKind::Player);
    CHECK_FALSE(moveTo(map, player, 49));
    CHECK(player.floorZ == Fixed{});
}

TEST_CASE("The player needs its height", "[play]") {
    Map map = twoRooms();
    MapObject player = put(map, ObjectKind::Player);

    // It measures 56. From 8 to 63 it does not fit
    map.sectors[1].ceilingHeight = Fixed::fromInt(63);
    CHECK_FALSE(moveTo(map, player, 49));
    map.sectors[1].ceilingHeight = Fixed::fromInt(64);
    CHECK(moveTo(map, player, 49));

    // It fits, but its head is too high
    player = put(map, ObjectKind::Player);
    player.z = Fixed::fromInt(9);
    CHECK_FALSE(moveTo(map, player, 49));
    player.flags |= doom::play::flags::kTeleport;
    CHECK(moveTo(map, player, 49));
}

TEST_CASE("Monsters do not jump", "[play]") {
    Map map = twoRooms();
    map.sectors[1].floorHeight = Fixed::fromInt(25);
    map.sectors[1].ceilingHeight = Fixed::fromInt(128);

    MapObject imp = put(map, ObjectKind::Troop, 96);
    CHECK_FALSE(moveTo(map, imp, 70));
    MapObject player = put(map, ObjectKind::Player, 96);
    CHECK(moveTo(map, player, 70));
}

TEST_CASE("Some lines stop what they let see", "[play]") {
    Map map = twoRooms();
    MapObject player = put(map, ObjectKind::Player);
    MapObject imp = put(map, ObjectKind::Troop);
    MapObject fire = put(map, ObjectKind::Troopshot);
    map.lines[1].flags |= Line::kBlocksMonsters;
    CHECK(moveTo(map, player, 49));
    CHECK_FALSE(moveTo(map, imp, 49));

    player = put(map, ObjectKind::Player);
    map.lines[1].flags |= Line::kBlocks;
    CHECK_FALSE(moveTo(map, player, 49));
    CHECK_FALSE(moveTo(map, imp, 49));
    CHECK(moveTo(map, fire, 60));
}
