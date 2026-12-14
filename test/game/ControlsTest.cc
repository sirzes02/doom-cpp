#include "game/Controls.h"

#include <initializer_list>

#include <catch2/catch_test_macros.hpp>

#include "app/Event.h"
#include "app/Keyboard.h"
#include "play/Player.h"

using doom::app::Key;
using doom::app::Keyboard;
using doom::game::Controls;
using doom::play::TicCommand;

namespace {

Keyboard holding(std::initializer_list<Key> keys) {
    Keyboard keyboard;
    for (const Key key : keys) {
        keyboard.handle({.type = doom::app::EventType::KeyDown, .key = key});
    }
    return keyboard;
}

TicCommand read(std::initializer_list<Key> keys) {
    return Controls().read(holding(keys));
}

} // namespace

TEST_CASE("Controls walks and runs", "[game]") {
    CHECK(read({}).forward == 0);
    CHECK(read({doom::app::kKeyUpArrow}).forward == 25);
    CHECK(read({doom::app::kKeyDownArrow}).forward == -25);
    CHECK(read({doom::app::kKeyUpArrow, doom::app::kKeyRightShift}).forward == 50);
    CHECK(read({doom::app::kKeyUpArrow, doom::app::kKeyDownArrow}).forward == 0);
}

TEST_CASE("Controls uses things with the space bar", "[game]") {
    CHECK_FALSE(read({}).use);
    CHECK(read({' '}).use);
}

TEST_CASE("Controls turns slowly at the start", "[game]") {
    Controls controls;
    const Keyboard left = holding({doom::app::kKeyLeftArrow});
    for (int tic = 0; tic < 5; ++tic) {
        CHECK(controls.read(left).turn == 320);
    }
    CHECK(controls.read(left).turn == 640);
    CHECK(controls.read(holding({doom::app::kKeyRightArrow, doom::app::kKeyRightShift})).turn == -1280);
    controls.read(holding({}));
    CHECK(controls.read(left).turn == 320);
}

TEST_CASE("Controls moves to the sides", "[game]") {
    CHECK(read({'.'}).side == 24);
    CHECK(read({','}).side == -24);
    const TicCommand strafe = read({doom::app::kKeyRightAlt, doom::app::kKeyLeftArrow});
    CHECK(strafe.side == -24);
    CHECK(strafe.turn == 0);
    // Not twice as fast
    CHECK(read({doom::app::kKeyRightAlt, doom::app::kKeyRightArrow, '.'}).side == 48);
    CHECK(read({doom::app::kKeyRightAlt, doom::app::kKeyRightArrow, '.', doom::app::kKeyRightShift}).side == 50);
}
