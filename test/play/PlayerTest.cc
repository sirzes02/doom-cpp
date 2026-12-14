#include "play/Player.h"

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/InfoIds.h"
#include "play/Level.h"
#include "play/MapLoader.h"
#include "play/MapObject.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Angle;
using doom::math::Fixed;
using doom::play::Level;
using doom::play::MapObject;
using doom::play::Player;
using doom::play::StateId;

namespace {

// Two rooms of 64x64 and the player at (32, 16) of the first one, looking at the north
Level makeLevel() {
    return Level(doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1"));
}

void update(Level& level, int tics) {
    for (int tic = 0; tic < tics; ++tic) {
        level.update();
    }
}

} // namespace

TEST_CASE("The player speeds up and slows down", "[play]") {
    Level level = makeLevel();
    const MapObject& body = *level.player().object;
    level.player().command.forward = 25;
    level.update();
    // 25 * 2048 is 0.78 units. The largest sine is a bit less than 1
    CHECK(body.y == Fixed::fromInt(16) + Fixed::fromRaw(51199));
    CHECK(body.momentumY == Fixed::fromRaw(46399));
    CHECK(body.state == StateId::PlayRun1);
    update(level, 4);
    CHECK(body.y.toInt() == 26);

    level.player().command.forward = 0;
    level.update();
    CHECK(body.y.toInt() == 29);
    update(level, 60);
    CHECK(body.momentumY == Fixed{});
    CHECK(body.state == StateId::Play);
}

TEST_CASE("The player turns and goes to the sides", "[play]") {
    Level level = makeLevel();
    MapObject& body = *level.player().object;
    level.player().command = {.forward = 0, .side = 24, .turn = -640};
    level.update();
    CHECK(body.angle == doom::math::kAngle90 - Angle::fromRaw(640U << 16));
    CHECK(body.x > Fixed::fromInt(32));

    // In the air it only turns
    body.momentumX = Fixed{};
    body.momentumY = Fixed{};
    body.z = Fixed::fromInt(30);
    level.update();
    CHECK(body.angle == doom::math::kAngle90 - Angle::fromRaw(1280U << 16));
    CHECK(body.momentumX == Fixed{});
}

TEST_CASE("The player slides along a wall", "[play]") {
    Level level = makeLevel();
    MapObject& body = *level.player().object;
    body.angle = doom::math::kAngle90 + doom::math::kAngle45; // to the north west
    level.player().command.forward = 25;
    update(level, 12);
    CHECK(body.x.toInt() >= 16);
    CHECK(body.y.toInt() > 32);
}

TEST_CASE("The eyes go up a step little by little", "[play]") {
    Level level = makeLevel();
    Player& player = level.player();
    CHECK(player.viewZ == Fixed::fromInt(41));
    player.object->momentumX = Fixed::fromInt(17);
    level.update(); // with a foot on the step of 8
    CHECK(player.object->z == Fixed::fromInt(8));
    CHECK(player.viewHeight == Fixed::fromInt(33));
    CHECK(player.viewHeightChange == Fixed::fromInt(1));

    player.object->momentumX = Fixed{};
    level.update();
    CHECK(player.viewZ == Fixed::fromInt(42));
    update(level, 10);
    CHECK(player.viewZ == Fixed::fromInt(49));
}

TEST_CASE("A hard fall bends the knees", "[play]") {
    Level level = makeLevel();
    Player& player = level.player();
    player.object->z = Fixed::fromInt(60);
    while (player.object->z > Fixed{}) {
        level.update();
    }
    CHECK(player.viewHeightChange < Fixed{});
    level.update();
    CHECK(player.viewHeight < doom::play::kViewHeight);
    update(level, 20);
    CHECK(player.viewHeight == doom::play::kViewHeight);

    // Never lower than a half
    player.viewHeight = Fixed::fromInt(1);
    level.update();
    CHECK(player.viewHeight == Fixed::fromRaw(doom::play::kViewHeight.raw() / 2));
}

TEST_CASE("Walking shakes the eyes, but not over the ceiling", "[play]") {
    Level level = makeLevel();
    Player& player = level.player();
    level.tic = 5; // a quarter of the cycle of 20 tics: the highest point
    player.object->momentumY = Fixed::fromInt(8);
    level.update();
    CHECK(player.bob == Fixed::fromInt(16)); // 8 * 8 / 4
    CHECK(player.viewZ.toInt() == 48);       // 41 and almost 8

    level.tic = 5;
    player.object->momentumY = Fixed::fromInt(8);
    player.object->ceilingZ = Fixed::fromInt(50);
    level.update();
    CHECK(player.viewZ == Fixed::fromInt(46));
}
