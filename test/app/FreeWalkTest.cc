#include "app/FreeWalk.h"

#include <initializer_list>
#include <stdexcept>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "app/Event.h"
#include "app/Keyboard.h"
#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::app::Keyboard;
using doom::math::Angle;
using doom::math::Fixed;
using doom::play::Level;

namespace {

// Two rooms of 64x64 and the player at (32, 16) of the first one, looking at the north
Level makeLevel() {
    return Level(doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1"));
}

void walkWith(Level& level, std::initializer_list<doom::app::Key> keys, int tics) {
    Keyboard keyboard;
    for (const doom::app::Key key : keys) {
        keyboard.handle({.type = doom::app::EventType::KeyDown, .key = key});
    }
    for (int tic = 0; tic < tics; ++tic) {
        doom::app::walk(level, keyboard);
    }
}

} // namespace

TEST_CASE("walk moves the player in the direction it looks", "[app]") {
    Level level = makeLevel();
    walkWith(level, {doom::app::kKeyUpArrow}, 4);
    CHECK(level.player().y.toInt() == 47); // the table's largest sine is a bit less than 1
    walkWith(level, {doom::app::kKeyDownArrow}, 1);
    CHECK(level.player().y.toInt() == 39);
    walkWith(level, {doom::app::kKeyUpArrow, doom::app::kKeyDownArrow}, 1); // both: nothing
    CHECK(level.player().y.toInt() == 39);
}

TEST_CASE("walk turns to both sides", "[app]") {
    Level level = makeLevel();
    level.player().angle = Angle{};
    walkWith(level, {doom::app::kKeyLeftArrow}, 1);
    CHECK(level.player().angle == Angle::fromRaw(640U << 16));
    walkWith(level, {doom::app::kKeyLeftArrow, doom::app::kKeyRightArrow}, 1); // both: nothing
    CHECK(level.player().angle == Angle::fromRaw(640U << 16));
}

TEST_CASE("walk slides along a wall and goes up the steps", "[app]") {
    Level level = makeLevel();
    level.player().angle = doom::math::kAngle90 + doom::math::kAngle45; // to the north west
    walkWith(level, {doom::app::kKeyUpArrow}, 6);
    CHECK(level.player().x.toInt() >= 16);
    CHECK(level.player().x.toInt() < 24);
    CHECK(level.player().y.toInt() == 49);

    level.player().angle = Angle{};
    walkWith(level, {doom::app::kKeyUpArrow}, 8);
    CHECK(level.player().z == Fixed::fromInt(8));
}

TEST_CASE("Level needs a player to move it", "[play]") {
    auto map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.things.clear();
    Level level(std::move(map));
    CHECK_THROWS_AS(level.player(), std::runtime_error);
}
