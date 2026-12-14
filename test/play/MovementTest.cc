#include "play/Movement.h"

#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/Info.h"
#include "play/InfoIds.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "play/MapObject.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::Level;
using doom::play::Line;
using doom::play::Map;
using doom::play::MapObject;
using doom::play::ObjectKind;

namespace {

// Two rooms of 64x64, without things. The floor of the second one is 8 units higher, and its ceiling is at 72
Level twoRooms() {
    Map map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.things.clear();
    return Level(std::move(map));
}

MapObject& put(Level& level, ObjectKind kind, int x = 32) {
    return level.add(doom::play::spawn(kind, level.map, Fixed::fromInt(x), Fixed::fromInt(32), level.random));
}

bool moveTo(Level& level, MapObject& object, int x) {
    return doom::play::tryMove(level.map, object, Fixed::fromInt(x), Fixed::fromInt(32));
}

// If a new thing can go from the middle of the first room to the step
bool reachesStep(Level& level, ObjectKind kind) {
    MapObject& object = put(level, kind);
    const bool result = moveTo(level, object, 49);
    doom::play::takeFromMap(level.map, object);
    return result;
}

} // namespace

TEST_CASE("A wall stops the player at its radius", "[play]") {
    Level level = twoRooms();
    MapObject& player = put(level, ObjectKind::Player);
    CHECK(moveTo(level, player, 16));
    CHECK_FALSE(moveTo(level, player, 15));
    CHECK(player.x == Fixed::fromInt(16));

    player.flags |= doom::play::flags::kNoClip;
    CHECK(moveTo(level, player, 15));
}

TEST_CASE("The player goes up a step", "[play]") {
    Level level = twoRooms();
    Map& map = level.map;
    MapObject& player = put(level, ObjectKind::Player);

    // With a foot on it, the floor is already the high one
    CHECK(moveTo(level, player, 49));
    CHECK(player.sector == map.sectors.data());
    CHECK(player.floorZ == Fixed::fromInt(8));
    CHECK(player.ceilingZ == Fixed::fromInt(72));
    CHECK(moveTo(level, player, 96));
    CHECK(player.sector == &map.sectors[1]);
    CHECK(map.sectors[0].objects.empty());
    CHECK(map.sectors[1].objects.size() == 1);
    doom::play::takeFromMap(map, player);

    map.sectors[1].ceilingHeight = Fixed::fromInt(128);
    map.sectors[1].floorHeight = Fixed::fromInt(24);
    CHECK(reachesStep(level, ObjectKind::Player));
    map.sectors[1].floorHeight = Fixed::fromInt(25);
    CHECK_FALSE(reachesStep(level, ObjectKind::Player));
}

TEST_CASE("The player needs its height", "[play]") {
    Level level = twoRooms();

    // It measures 56. From 8 to 63 it does not fit
    level.map.sectors[1].ceilingHeight = Fixed::fromInt(63);
    CHECK_FALSE(reachesStep(level, ObjectKind::Player));
    level.map.sectors[1].ceilingHeight = Fixed::fromInt(64);
    CHECK(reachesStep(level, ObjectKind::Player));

    // It fits, but its head is too high
    MapObject& player = put(level, ObjectKind::Player);
    player.z = Fixed::fromInt(9);
    CHECK_FALSE(moveTo(level, player, 49));
    player.flags |= doom::play::flags::kTeleport;
    CHECK(moveTo(level, player, 49));
}

TEST_CASE("Monsters do not jump", "[play]") {
    Level level = twoRooms();
    level.map.sectors[1].floorHeight = Fixed::fromInt(25);
    level.map.sectors[1].ceilingHeight = Fixed::fromInt(128);

    MapObject& imp = put(level, ObjectKind::Troop, 96);
    CHECK_FALSE(moveTo(level, imp, 70));
    doom::play::takeFromMap(level.map, imp);
    CHECK(moveTo(level, put(level, ObjectKind::Player, 96), 70));
}

TEST_CASE("Some lines stop what they let see", "[play]") {
    Level level = twoRooms();
    level.map.lines[1].flags |= Line::kBlocksMonsters;
    CHECK(reachesStep(level, ObjectKind::Player));
    CHECK_FALSE(reachesStep(level, ObjectKind::Troop));

    level.map.lines[1].flags |= Line::kBlocks;
    CHECK_FALSE(reachesStep(level, ObjectKind::Player));
    CHECK_FALSE(reachesStep(level, ObjectKind::Troop));
    CHECK(reachesStep(level, ObjectKind::Troopshot));
}

TEST_CASE("The solid things stop the others", "[play]") {
    Level level = twoRooms();
    MapObject& barrel = put(level, ObjectKind::Barrel, 100);
    MapObject& player = put(level, ObjectKind::Player);

    // Their radiuses are 10 and 16, also when it is under its feet or over its head
    CHECK(moveTo(level, player, 74));
    CHECK_FALSE(moveTo(level, player, 75));
    barrel.z = Fixed::fromInt(1000);
    CHECK_FALSE(moveTo(level, player, 75));

    // It moves away: where it was is free
    barrel.z = barrel.floorZ;
    CHECK(moveTo(level, barrel, 110));
    CHECK(moveTo(level, player, 84));
    CHECK_FALSE(moveTo(level, player, 85));
    barrel.flags &= ~doom::play::flags::kSolid;
    CHECK(moveTo(level, player, 85));
}

TEST_CASE("A thing of the next block also stops", "[play]") {
    Level level = twoRooms();
    // The second block starts at 120. The player is stopped before it gets there
    put(level, ObjectKind::Barrel, 120);
    MapObject& player = put(level, ObjectKind::Player);
    CHECK(level.map.blockMap.objectsAt(1, 0).size() == 1);
    CHECK(moveTo(level, player, 94));
    CHECK_FALSE(moveTo(level, player, 95));
}
