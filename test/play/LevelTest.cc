#include "play/Level.h"

#include <stdexcept>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/InfoIds.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "play/MapObject.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::Level;
using doom::play::Map;
using doom::play::ObjectKind;

namespace {

Map twoRooms() {
    return doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
}

} // namespace

TEST_CASE("Level starts with the things of the map", "[play]") {
    Level level(twoRooms());
    REQUIRE(level.map.sectors[0].objects.size() == 1);
    CHECK(level.player().object == level.map.sectors[0].objects[0]);
    CHECK(level.player().object->y == Fixed::fromInt(16));
}

TEST_CASE("Level needs a player to move it", "[play]") {
    Map map = twoRooms();
    map.things.clear();
    Level level(std::move(map));
    CHECK_THROWS_AS(level.player(), std::runtime_error);
}

TEST_CASE("Level forgets a thing that ends", "[play]") {
    Level level(twoRooms());
    // The smoke of a shot lasts 16 tics
    level.add(doom::play::spawn(ObjectKind::Puff, level.map, Fixed::fromInt(96), Fixed::fromInt(32), level.random));
    const auto count = [&] { return level.map.sectors[1].objects.size(); };
    for (int tic = 0; tic < 15; ++tic) {
        level.update();
    }
    CHECK(count() == 1);
    level.update();
    CHECK(count() == 0);
    level.update(); // now it is deleted
    CHECK(level.map.sectors[0].objects.size() == 1);
}
