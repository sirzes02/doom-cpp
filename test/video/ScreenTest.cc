#include "video/Screen.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>

using doom::video::Screen;

namespace {

// 2 pixels wide and 3 high, drawn from its second column. The first column has a hole in the middle and the second one
// is empty
std::vector<std::byte> makePatch() {
    const std::vector<std::uint8_t> numbers = {
        2,    0, 3, 0, 1, 0, 0, 0, // width, height, left, top
        16,   0, 0, 0,             // where the first column starts
        27,   0, 0, 0,             // where the second column starts
        0,    1, 0, 7, 0,          // row 0: one pixel, of color 7
        2,    1, 0, 8, 0,          // row 2: one pixel, of color 8
        0xff,                      // end of the first column
        0xff,                      // end of the second column
    };
    std::vector<std::byte> patch(numbers.size());
    std::ranges::transform(numbers, patch.begin(), [](std::uint8_t number) { return std::byte{number}; });
    return patch;
}

int pixelAt(const Screen& screen, int x, int y) {
    return screen.pixels()[(static_cast<std::size_t>(y) * Screen::kWidth) + static_cast<std::size_t>(x)];
}

bool isEmpty(const Screen& screen) {
    return std::ranges::all_of(screen.pixels(), [](std::uint8_t pixel) { return pixel == 0; });
}

} // namespace

TEST_CASE("Screen draws a patch and leaves its holes alone", "[video]") {
    Screen screen;
    screen.drawPatch(11, 20, makePatch());
    CHECK(pixelAt(screen, 10, 20) == 7);
    CHECK(pixelAt(screen, 10, 21) == 0);
    CHECK(pixelAt(screen, 10, 22) == 8);
    CHECK(pixelAt(screen, 11, 20) == 0);
}

TEST_CASE("Screen ignores a patch that does not fit", "[video]") {
    Screen screen;
    screen.drawPatch(0, 0, makePatch()); // its first column would be at -1
    screen.drawPatch(Screen::kWidth, 0, makePatch());
    screen.drawPatch(1, Screen::kHeight - 2, makePatch());
    CHECK(isEmpty(screen));
}

TEST_CASE("Screen rejects a damaged patch", "[video]") {
    Screen screen;
    auto cut = makePatch();
    cut.resize(cut.size() - 2); // without the end of its columns
    CHECK_THROWS_AS(screen.drawPatch(1, 0, cut), std::out_of_range);

    auto tooLong = makePatch();
    tooLong[16] = std::byte{200}; // the first post starts below the screen
    CHECK_THROWS_AS(screen.drawPatch(1, 0, tooLong), std::out_of_range);
}
