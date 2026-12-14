#include "app/ImpWalk.h"

#include <catch2/catch_test_macros.hpp>

#include "app/Event.h"
#include "app/Keyboard.h"

using doom::app::EventType;
using doom::app::ImpWalk;
using doom::app::Keyboard;

TEST_CASE("ImpWalk moves while an arrow is down", "[app]") {
    ImpWalk imp;
    Keyboard keyboard;
    const int x = imp.x();
    const int y = imp.y();
    imp.update(keyboard);
    CHECK(imp.x() == x);

    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyRightArrow});
    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyUpArrow});
    imp.update(keyboard);
    CHECK(imp.x() == x + 2);
    CHECK(imp.y() == y - 2);

    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyLeftArrow}); // against the right one
    imp.update(keyboard);
    CHECK(imp.x() == x + 2);
}

TEST_CASE("ImpWalk changes its picture every 6 tics and stays on the screen", "[app]") {
    ImpWalk imp;
    Keyboard keyboard;
    keyboard.handle({.type = EventType::KeyDown, .key = doom::app::kKeyLeftArrow});
    CHECK(imp.sprite() == "TROOA1");
    for (int tic = 0; tic < 6; ++tic) {
        imp.update(keyboard);
    }
    CHECK(imp.sprite() == "TROOB1");
    for (int tic = 0; tic < 18; ++tic) {
        imp.update(keyboard);
    }
    CHECK(imp.sprite() == "TROOA1");

    for (int tic = 0; tic < 1000; ++tic) {
        imp.update(keyboard);
    }
    CHECK(imp.x() == 40);
    keyboard.handle({.type = EventType::KeyUp, .key = doom::app::kKeyLeftArrow});
    imp.update(keyboard);
    CHECK(imp.sprite() == "TROOA1");
}
