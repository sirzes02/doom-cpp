#include "play/Switches.h"

#include <cstddef>
#include <string>
#include <tuple>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "math/Fixed.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::Level;
using doom::play::Map;

namespace {

// The wall of the first room is a switch, and the second room has its tag. It can be a door: from 8 to 72, or to 124
Map switchMap(int special) {
    Map map = doom::play::loadMap(doom::wad::WadFile(doom::testsupport::makeTwoRooms()), "E1M1");
    map.lines[0].special = special;
    map.lines[0].tag = map.sectors[1].tag;
    map.sides[0].middleTexture = "SW1COMP";
    return map;
}

void use(Level& level) {
    doom::play::useLine(level, level.map.lines[0], *level.player().object);
}

void update(Level& level, int tics) {
    for (int tic = 0; tic < tics; ++tic) {
        level.update();
    }
}

const std::string& texture(const Level& level) {
    return level.map.sides[0].middleTexture;
}

} // namespace

TEST_CASE("A switch moves the doors with its tag", "[play]") {
    // What it does in a tic, from 72, and if it works again
    const auto [special, height, isButton] = GENERATE(
        std::tuple(29, 74, false), std::tuple(50, 70, false), std::tuple(103, 74, false), std::tuple(111, 80, false),
        std::tuple(112, 80, false), std::tuple(113, 64, false), std::tuple(42, 70, true), std::tuple(61, 74, true),
        std::tuple(63, 74, true), std::tuple(114, 80, true), std::tuple(115, 80, true), std::tuple(116, 64, true));
    Level level(switchMap(special));
    use(level);
    CHECK(texture(level) == "SW2COMP");
    CHECK(level.map.sectors[0].mover == nullptr);
    update(level, 1);
    CHECK(level.map.sectors[1].ceilingHeight == Fixed::fromInt(height));
    CHECK((level.map.lines[0].special != 0) == isButton);
    update(level, 33);
    CHECK(texture(level) == "SW2COMP");
    update(level, 1);
    CHECK(texture(level) == (isButton ? "SW1COMP" : "SW2COMP"));
    CHECK(level.buttons.empty());
}

TEST_CASE("A switch does not move if it does nothing", "[play]") {
    Level level(switchMap(61));
    level.map.lines[0].tag = 99;
    use(level);
    CHECK(texture(level) == "SW1COMP");

    // The door is already moving
    level.map.lines[0].tag = level.map.sectors[1].tag;
    use(level);
    use(level);
    CHECK(texture(level) == "SW2COMP");
    CHECK(level.buttons.size() == 1);
}

TEST_CASE("Some switches need a key", "[play]") {
    // The colors are 0, blue; 1, yellow; and 2, red
    const auto [special, color] = GENERATE(std::tuple(99, 0), std::tuple(133, 0), std::tuple(134, 2),
                                           std::tuple(135, 2), std::tuple(136, 1), std::tuple(137, 1));
    Level level(switchMap(special));
    auto& cards = level.player().cards;
    cards.fill(true);
    cards.at(static_cast<std::size_t>(color)) = false;
    use(level);
    CHECK(texture(level) == "SW1COMP");
    cards.at(static_cast<std::size_t>(color)) = true;
    use(level);
    CHECK(texture(level) == "SW2COMP");
    update(level, 1);
    CHECK(level.map.sectors[1].ceilingHeight == Fixed::fromInt(80));
}

TEST_CASE("A switch can be in any texture of its wall", "[play]") {
    Level level(switchMap(61));
    auto& side = level.map.sides[0];
    side.middleTexture = "STARTAN3";
    side.bottomTexture = "SW2SKULL"; // it starts pressed
    use(level);
    CHECK(side.bottomTexture == "SW1SKULL");
    CHECK(side.middleTexture == "STARTAN3");
    update(level, 35);
    CHECK(side.bottomTexture == "SW2SKULL");
}
