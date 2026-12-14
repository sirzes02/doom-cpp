#include "render/Draw.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "render/Textures.h"
#include "video/Screen.h"

using doom::math::Fixed;
using doom::render::Texture;
using doom::video::Screen;

namespace {

int pixelAt(const Screen& screen, int x, int y) {
    return screen.pixels()[(static_cast<std::size_t>(y) * Screen::kWidth) + static_cast<std::size_t>(x)];
}

} // namespace

TEST_CASE("drawColumn stretches a column of a texture", "[render]") {
    // Each pixel is the number of its row
    std::array<std::uint8_t, Texture::kRows> rows{};
    std::iota(rows.begin(), rows.end(), std::uint8_t{0});
    Screen screen;

    // Twice as large, with its row 10 at the center of the screen
    doom::render::drawColumn(screen, 7, 90, 120,
                             {.pixels = rows, .top = Fixed::fromInt(10), .scale = Fixed::fromInt(2)});
    CHECK(pixelAt(screen, 7, 89) == 0);
    CHECK(pixelAt(screen, 7, 90) == 5);
    CHECK(pixelAt(screen, 7, 100) == 10);
    CHECK(pixelAt(screen, 7, 102) == 10); // the step is a bit less than 1/2: 0xffffffff instead of 2 to the 32
    CHECK(pixelAt(screen, 7, 103) == 11);
    CHECK(pixelAt(screen, 7, 121) == 0);
    CHECK(pixelAt(screen, 8, 100) == 0);

    // It is repeated every 128 rows
    doom::render::drawColumn(screen, 9, 100, 100,
                             {.pixels = rows, .top = Fixed::fromInt(130), .scale = Fixed::fromInt(1)});
    CHECK(pixelAt(screen, 9, 100) == 2);

    doom::render::drawColumn(screen, 8, 100, 99,
                             {.pixels = rows, .top = Fixed::fromInt(10), .scale = Fixed::fromInt(1)});
    CHECK(pixelAt(screen, 8, 100) == 0);
}
