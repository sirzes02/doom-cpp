#include "video/Palette.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>

using doom::video::readPalette;

TEST_CASE("readPalette reads the colors of the palette asked for", "[video]") {
    std::vector<std::byte> playpal(std::size_t{768} * 2);
    playpal[768 + 3] = std::byte{10}; // second palette, color 1
    playpal[768 + 4] = std::byte{20};
    playpal[768 + 5] = std::byte{30};

    const auto palette = readPalette(playpal, 1);
    CHECK(palette[0].red == 0);
    CHECK(palette[1].red == 10);
    CHECK(palette[1].green == 20);
    CHECK(palette[1].blue == 30);
    CHECK_THROWS_AS(readPalette(playpal, 2), std::out_of_range);
}
