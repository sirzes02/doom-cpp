#include "play/Momentum.h"

#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/Info.h"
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

// Two rooms of 64x64, without things
Level twoRooms() {
    Map map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.things.clear();
    return Level(std::move(map));
}

MapObject& put(Level& level, ObjectKind kind) {
    return level.add(doom::play::spawn(kind, level.map, Fixed::fromInt(32), Fixed::fromInt(32), level.random));
}

} // namespace

TEST_CASE("The floor slows things down until they stop", "[play]") {
    Level level = twoRooms();
    MapObject& barrel = put(level, ObjectKind::Barrel);
    barrel.momentumX = Fixed::fromInt(1);
    level.update();
    CHECK(barrel.x == Fixed::fromInt(33));
    CHECK(barrel.momentumX == Fixed::fromRaw(0xe800));

    barrel.momentumX = Fixed::fromRaw(0xfff);
    level.update();
    CHECK(barrel.momentumX == Fixed{});

    // Not in the air
    barrel.z = Fixed::fromInt(50);
    barrel.momentumX = Fixed::fromInt(1);
    level.update();
    CHECK(barrel.momentumX == Fixed::fromInt(1));
}

TEST_CASE("A wall stops a thing", "[play]") {
    Level level = twoRooms();
    level.map.sectors[1].ceilingHeight = Fixed{}; // a closed door
    MapObject& imp = put(level, ObjectKind::Troop);

    // To the east in two halves of 10: the first one fits
    imp.momentumX = Fixed::fromInt(20);
    level.update();
    CHECK(imp.x == Fixed::fromInt(42));
    CHECK(imp.momentumX == Fixed{});

    // To the west at once, like in the original
    imp.momentumX = Fixed::fromInt(-30);
    level.update();
    CHECK(imp.x == Fixed::fromInt(42));
    CHECK(imp.momentumX == Fixed{});
}

TEST_CASE("Things fall faster and faster", "[play]") {
    Level level = twoRooms();
    MapObject& barrel = put(level, ObjectKind::Barrel);
    barrel.z = Fixed::fromInt(20);
    std::vector<int> heights;
    for (int tic = 0; tic < 7; ++tic) {
        level.update();
        heights.push_back(barrel.z.toInt());
    }
    CHECK(heights == std::vector<int>{20, 18, 15, 11, 6, 0, 0});
    CHECK(barrel.momentumZ == Fixed{});

    barrel.z = Fixed::fromInt(20);
    barrel.flags |= doom::play::flags::kNoGravity;
    level.update();
    level.update();
    CHECK(barrel.z == Fixed::fromInt(20));
}

TEST_CASE("The ceiling stops what goes up", "[play]") {
    Level level = twoRooms();
    MapObject& barrel = put(level, ObjectKind::Barrel); // it measures 42, in a room of 128
    barrel.momentumZ = Fixed::fromInt(100);
    level.update();
    CHECK(barrel.z == Fixed::fromInt(86));
    CHECK(barrel.momentumZ == Fixed{});
}

TEST_CASE("A dead body does not stop at the edge of a step", "[play]") {
    Level level = twoRooms();
    MapObject& body = put(level, ObjectKind::Barrel);
    REQUIRE(doom::play::tryMove(level.map, body, Fixed::fromInt(60), Fixed::fromInt(32)));
    body.z = body.floorZ;
    body.momentumX = Fixed::fromRaw(-0x4001);
    body.flags |= doom::play::flags::kCorpse;
    level.update();
    CHECK(body.momentumX == Fixed::fromRaw(-0x4001));
    body.momentumX = Fixed::fromRaw(-0x4000);
    level.update();
    CHECK(body.momentumX == Fixed::fromRaw(-0x3a00));
}
