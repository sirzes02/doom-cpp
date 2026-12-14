#include "play/Specials.h"

#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::Level;
using doom::play::Map;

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
