#include "app/ScreenPpm.h"

#include <cstddef>

#include <catch2/catch_test_macros.hpp>

#include "video/Palette.h"
#include "video/Screen.h"

using doom::app::screenToPpm;
using doom::video::Palette;
using doom::video::Screen;

TEST_CASE("screenToPpm writes a header and the color of each pixel", "[app]") {
    Palette palette;
    palette[0] = {.red = 'R', .green = 'G', .blue = 'B'};
    const auto image = screenToPpm(Screen{}, palette);
    CHECK(image.starts_with("P6\n320 200\n255\nRGBRGB"));
    CHECK(image.size() == 15 + (std::size_t{320} * 200 * 3));
}
