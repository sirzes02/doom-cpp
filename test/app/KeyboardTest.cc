#include "app/Keyboard.h"

#include <catch2/catch_test_macros.hpp>

#include "app/Event.h"

using doom::app::EventType;
using doom::app::Keyboard;

TEST_CASE("Keyboard remembers a key until it is released", "[app]") {
    Keyboard keyboard;
    CHECK_FALSE(keyboard.isDown('a'));
    keyboard.handle({.type = EventType::KeyDown, .key = 'a'});
    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyPause});
    CHECK(keyboard.isDown('a'));
    CHECK(keyboard.isDown(doom::app::kKeyPause));
    CHECK_FALSE(keyboard.isDown('b'));

    keyboard.handle({.type = EventType::KeyUp, .key = 'a'});
    CHECK_FALSE(keyboard.isDown('a'));
    CHECK(keyboard.isDown(doom::app::kKeyPause));
}
