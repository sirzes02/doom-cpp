#include "math/Random.h"

#include <catch2/catch_test_macros.hpp>

using doom::math::Random;

TEST_CASE("Random starts at the second number of the table", "[math]") {
    Random random;
    CHECK(random.next() == 8);
    CHECK(random.next() == 109);
    CHECK(random.next() == 220);
}

TEST_CASE("Random goes back to the start after 256 numbers", "[math]") {
    Random random;
    int sum = 0;
    for (int i = 0; i < 255; ++i) {
        sum += random.next();
    }
    CHECK(sum == 32986); // of the whole table: a mistyped number changes it
    CHECK(random.next() == 0);
    CHECK(random.next() == 8);
}

TEST_CASE("Random::reset repeats the sequence", "[math]") {
    Random random;
    random.next();
    random.next();
    random.reset();
    CHECK(random.next() == 8);
}

TEST_CASE("Each Random advances on its own", "[math]") {
    Random play;
    Random menu;
    play.next();
    play.next();
    CHECK(menu.next() == 8);
}
