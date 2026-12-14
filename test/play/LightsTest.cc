#include "play/Lights.h"

#include <cstddef>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "play/Level.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "play/Specials.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::play::Level;
using doom::play::Map;

namespace {

// The second room is special and has a light of 200. The first one has 160, and there are no things
Level makeLevel(int special, int lightAround = 160) {
    Map map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.things.clear();
    map.sectors[0].lightLevel = lightAround;
    map.sectors[1].lightLevel = 200;
    map.sectors[1].special = special;
    return Level(std::move(map));
}

// The light of the second room after each tic
std::vector<int> lights(Level& level, int tics) {
    std::vector<int> levels;
    for (int i = 0; i < tics; ++i) {
        level.update();
        levels.push_back(level.map.sectors[1].lightLevel);
    }
    return levels;
}

// How many tics each light lasts
std::vector<int> lengths(const std::vector<int>& levels) {
    std::vector<int> result;
    for (std::size_t i = 0; i < levels.size(); ++i) {
        if (i == 0 || levels[i] != levels[i - 1]) {
            result.push_back(0);
        }
        ++result.back();
    }
    return result;
}

} // namespace

TEST_CASE("sectorAcross and lowestLightAround look at the other side of the lines", "[play]") {
    const Level level = makeLevel(0);
    const Map& map = level.map;
    CHECK(doom::play::sectorAcross(map.lines[1], map.sectors[0]) == &map.sectors[1]);
    CHECK(doom::play::sectorAcross(map.lines[1], map.sectors[1]) == map.sectors.data());
    CHECK(doom::play::sectorAcross(map.lines[0], map.sectors[0]) == nullptr);
    CHECK(doom::play::lowestLightAround(map.sectors[1]) == 160);
    CHECK(doom::play::lowestLightAround(map.sectors[0]) == 160); // its own
}

TEST_CASE("A glow goes down and up", "[play]") {
    Level level = makeLevel(8);
    CHECK(level.map.sectors[1].special == 0);
    CHECK(lights(level, 11) == std::vector<int>{192, 184, 176, 168, 168, 176, 184, 192, 192, 184, 176});
}

TEST_CASE("A strobe is bright for 5 tics", "[play]") {
    Level slow = makeLevel(12);
    const auto levels = lights(slow, 80);
    CHECK(levels.front() == 160);
    CHECK(lengths(levels) == std::vector<int>{35, 5, 35, 5});

    Level fast = makeLevel(13);
    CHECK(lengths(lights(fast, 40)) == std::vector<int>{15, 5, 15, 5});

    // With the same light around, it goes to 0
    Level alone = makeLevel(12, 200);
    CHECK(lights(alone, 1).front() == 0);
}

TEST_CASE("Some strobes do not start together", "[play]") {
    // The first random number is 8: (8 & 7) + 1 is 1 tic. The slime that hurts is still special
    Level slime = makeLevel(4);
    CHECK(slime.map.sectors[1].special == 4);
    CHECK(slime.random.next() == 109);
    CHECK(lengths(lights(slime, 20)) == std::vector<int>{15, 5});

    Level fast = makeLevel(2);
    CHECK(fast.map.sectors[1].special == 0);
    CHECK(lengths(lights(fast, 20)) == std::vector<int>{15, 5});
    Level slow = makeLevel(3);
    CHECK(lengths(lights(slow, 40)) == std::vector<int>{35, 5});
}

TEST_CASE("A flash goes off for a moment", "[play]") {
    // Random numbers: 8, 109, 220, 222, 241. Off at once, 6 tics; on, 65; off, 7; on, 65
    Level level = makeLevel(1);
    const auto levels = lights(level, 143);
    CHECK(levels.front() == 160);
    CHECK(lengths(levels) == std::vector<int>{6, 65, 7, 65});
}

TEST_CASE("A fire changes every 4 tics", "[play]") {
    // Random numbers: 8, 109, 220, 222. With & 3, they are 0, 1, 0 and 2, times 16
    Level level = makeLevel(17);
    CHECK(lights(level, 16) ==
          std::vector<int>{200, 200, 200, 200, 200, 200, 200, 184, 184, 184, 184, 200, 200, 200, 200, 176});
}
