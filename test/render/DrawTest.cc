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
    // The light gives 100 more to each color
    std::array<std::uint8_t, 256> colors{};
    std::iota(colors.begin(), colors.end(), std::uint8_t{100});
    Screen screen;

    // Twice as large, with its row 10 at the center of the screen
    doom::render::drawColumn(
        screen, 7, 90, 120,
        {.pixels = rows, .top = Fixed::fromInt(10), .step = Fixed::fromRaw(0x8000), .colors = colors});
    CHECK(pixelAt(screen, 7, 89) == 0);
    CHECK(pixelAt(screen, 7, 90) == 105);
    CHECK(pixelAt(screen, 7, 100) == 110);
    CHECK(pixelAt(screen, 7, 101) == 110);
    CHECK(pixelAt(screen, 7, 102) == 111);
    CHECK(pixelAt(screen, 7, 121) == 0);
    CHECK(pixelAt(screen, 8, 100) == 0);

    // It is repeated every 128 rows
    doom::render::drawColumn(screen, 9, 100, 100,
                             {.pixels = rows, .top = Fixed::fromInt(130), .step = Fixed::fromInt(1), .colors = colors});
    CHECK(pixelAt(screen, 9, 100) == 102);

    doom::render::drawColumn(screen, 8, 100, 99,
                             {.pixels = rows, .top = Fixed::fromInt(10), .step = Fixed::fromInt(1), .colors = colors});
    CHECK(pixelAt(screen, 8, 100) == 0);
}

TEST_CASE("drawSpan goes through a flat in any direction", "[render]") {
    // Each pixel is its column, and 100 more from the row 32 on
    std::array<std::uint8_t, std::size_t{64} * 64> flat{};
    for (std::size_t i = 0; i < flat.size(); ++i) {
        flat[i] = static_cast<std::uint8_t>((i % 64) + (i / 64 >= 32 ? 100 : 0));
    }
    std::array<std::uint8_t, 256> colors{};
    std::iota(colors.begin(), colors.end(), std::uint8_t{1}); // 1 more to each color
    Screen screen;

    // Half a column to the right and 2 rows up for each pixel, from the column 62 and the row 33
    doom::render::drawSpan(screen, 5, 10, 14,
                           {.pixels = flat,
                            .x = 62U << 16,
                            .y = 33U << 16,
                            .stepX = Fixed::fromRaw(0x8000),
                            .stepY = Fixed::fromInt(-2),
                            .colors = colors});
    CHECK(pixelAt(screen, 9, 5) == 0);
    CHECK(pixelAt(screen, 10, 5) == 163);
    CHECK(pixelAt(screen, 11, 5) == 63);
    CHECK(pixelAt(screen, 12, 5) == 64);
    CHECK(pixelAt(screen, 14, 5) == 1); // it is repeated
    CHECK(pixelAt(screen, 15, 5) == 0);
}
