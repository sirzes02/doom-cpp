#include "app/FreeWalk.h"

#include <catch2/catch_test_macros.hpp>

#include "app/Event.h"
#include "app/Keyboard.h"
#include "math/Angle.h"
#include "math/Fixed.h"

using doom::app::EventType;
using doom::app::FreeWalk;
using doom::app::Keyboard;
using doom::math::Angle;
using doom::math::Fixed;

TEST_CASE("FreeWalk walks in the direction it looks", "[app]") {
    FreeWalk walk(Fixed::fromInt(100), Fixed{}, doom::math::kAngle90);
    Keyboard keyboard;
    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyUpArrow});
    for (int tic = 0; tic < 10; ++tic) {
        walk.update(keyboard);
    }
    CHECK(walk.y().toInt() == 79); // the table's largest sine is a bit less than 1
    CHECK(walk.x().toInt() == 99);

    keyboard.handle({.type = EventType::KeyUp, .key = doom::app::kKeyUpArrow});
    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyDownArrow});
    walk.update(keyboard);
    CHECK(walk.y().toInt() == 71);
}

TEST_CASE("FreeWalk turns to both sides", "[app]") {
    FreeWalk walk(Fixed{}, Fixed{}, Angle{});
    Keyboard keyboard;
    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyLeftArrow});
    walk.update(keyboard);
    CHECK(walk.angle() == Angle::fromRaw(640U << 16));
    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyRightArrow}); // both: nothing
    walk.update(keyboard);
    CHECK(walk.angle() == Angle::fromRaw(640U << 16));
}
