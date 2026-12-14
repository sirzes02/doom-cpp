#include "app/TicCounter.h"

#include <chrono>

#include <catch2/catch_test_macros.hpp>

using doom::app::TicCounter;
using namespace std::chrono_literals;

namespace {

// The tics of 10 seconds of game on a monitor that shows `rate` pictures per second
int ticsInTenSeconds(int rate) {
    TicCounter counter;
    int tics = 0;
    for (int picture = 1; picture <= rate * 10; ++picture) {
        tics += counter.advanceTo(std::chrono::microseconds(1s) * picture / rate);
    }
    return tics;
}

} // namespace

TEST_CASE("TicCounter runs 35 tics per second on every monitor", "[app]") {
    CHECK(ticsInTenSeconds(30) == 350);
    CHECK(ticsInTenSeconds(60) == 350);
    CHECK(ticsInTenSeconds(144) == 350);
}

TEST_CASE("TicCounter gives each tic once", "[app]") {
    TicCounter counter;
    CHECK(counter.advanceTo(28ms) == 0); // a tic lasts 28.57 ms
    CHECK(counter.advanceTo(29ms) == 1);
    CHECK(counter.advanceTo(30ms) == 0);
}

TEST_CASE("TicCounter does not run all the tics of a long pause", "[app]") {
    TicCounter counter;
    CHECK(counter.advanceTo(60s) == TicCounter::kMaxTics);
    CHECK(counter.advanceTo(60s) == 0);
}
