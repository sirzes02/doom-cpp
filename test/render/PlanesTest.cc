#include "render/Planes.h"

#include <cstddef>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "render/Graphics.h"
#include "render/View.h"
#include "support/MakeTextures.h"
#include "video/Screen.h"
#include "wad/WadFile.h"

using doom::math::Angle;
using doom::math::Fixed;
using doom::math::kAngle90;
using doom::render::Graphics;
using doom::render::Planes;
using doom::render::View;
using doom::testsupport::makePatch;
using doom::testsupport::makeTexture;
using doom::testsupport::makeTextures;
using doom::testsupport::place;
using doom::testsupport::plainFlat;
using doom::video::Screen;
using doom::wad::WadFile;

namespace {

// Two flats where each pixel is its column or its row, and a sky where it is the sum of both
const Graphics& graphics() {
    static const Graphics kGraphics = [] {
        std::string columns;
        std::string rows;
        for (int i = 0; i < 64 * 64; ++i) {
            columns += static_cast<char>(i % 64);
            rows += static_cast<char>(i / 64);
        }
        std::vector<std::string> sky(64);
        for (int x = 0; x < 64; ++x) {
            for (int y = 0; y < 128; ++y) {
                sky[static_cast<std::size_t>(x)] += static_cast<char>(x + y);
            }
        }
        return Graphics(WadFile(makeTextures(
            {makePatch(sky)}, {makeTexture("FIRST", 64, 128, {place(0)}), makeTexture("SKY1", 64, 128, {place(0)})},
            {{.name = "COLUMNS", .pixels = columns}, {.name = "ROWS", .pixels = rows}, plainFlat("LIGHT", '\xff')})));
    }();
    return kGraphics;
}

struct Scene {
    View view;
    Screen screen;
    Planes planes{view, graphics(), screen};

    explicit Scene(Angle angle = Angle{}) {
        // At x = 32.5 and y = 30.5
        view.setCamera(
            {.x = Fixed::fromRaw(0x208000), .y = Fixed::fromRaw(0x1e8000), .z = Fixed::fromInt(40), .angle = angle});
    }

    // Everything under row 110, at height 0
    void addFloor(const char* picture, int lightLevel = 255) {
        const std::size_t plane = planes.reserve(planes.find(Fixed{}, picture, lightLevel), {.first = 0, .last = 319});
        for (int x = 0; x < View::kWidth; ++x) {
            planes.add(plane, x, {.first = 110, .last = 199});
        }
        planes.draw();
    }

    int pixelAt(int x, int y) const {
        return screen.pixels()[(static_cast<std::size_t>(y) * Screen::kWidth) + static_cast<std::size_t>(x)];
    }
};

} // namespace

TEST_CASE("Planes puts together what is equal", "[render]") {
    Scene scene;
    const std::size_t floor = scene.planes.find(Fixed{}, "ROWS", 160);
    CHECK(scene.planes.find(Fixed{}, "ROWS", 160) == floor);
    CHECK(scene.planes.find(Fixed::fromInt(8), "ROWS", 160) != floor);
    CHECK(scene.planes.find(Fixed{}, "COLUMNS", 160) != floor);
    CHECK(scene.planes.find(Fixed{}, "ROWS", 176) != floor);
    // All the skies are the same one
    CHECK(scene.planes.find(Fixed::fromInt(8), "F_SKY1", 160) == scene.planes.find(Fixed{}, "F_SKY1", 0));
}

TEST_CASE("Planes makes another one if the columns have something", "[render]") {
    Scene scene;
    const std::size_t floor = scene.planes.find(Fixed{}, "ROWS", 160);
    CHECK(scene.planes.reserve(floor, {.first = 10, .last = 20}) == floor);
    scene.planes.add(floor, 15, {.first = 100, .last = 99}); // nothing
    CHECK(scene.planes.reserve(floor, {.first = 15, .last = 30}) == floor);
    scene.planes.add(floor, 15, {.first = 100, .last = 110});
    CHECK(scene.planes.reserve(floor, {.first = 16, .last = 40}) == floor);
    CHECK(scene.planes.reserve(floor, {.first = 5, .last = 15}) != floor);
}

TEST_CASE("Planes puts each point of a floor in its place", "[render]") {
    // The row 140 is 40.5 pixels under the center: a floor 40 under the eyes is seen there at 40 * 160 / 40.5 = 158
    Scene east;
    east.addFloor("COLUMNS");
    CHECK(east.pixelAt(160, 140) == 62); // x = 32.5 + 158 = 190.5, and it is repeated every 64
    CHECK(east.pixelAt(160, 109) == 0);  // there is no floor here

    Scene rows;
    rows.addFloor("ROWS");
    // y = 30.5, and the rows go to the south: -30.5 + 64 = 33.5. The angle where the row starts is rounded, and here
    // that moves it a bit more than half a unit
    CHECK(rows.pixelAt(160, 140) == 32);
    CHECK(rows.pixelAt(200, 140) == 8); // 40 pixels to the right, 39.5 units to the south

    Scene north(kAngle90);
    north.addFloor("ROWS");
    CHECK(north.pixelAt(160, 140) == 3); // y = 30.5 + 158 = 188.5: -188.5 + 192
}

TEST_CASE("Planes are darker farther away", "[render]") {
    Scene scene;
    scene.addFloor("LIGHT", 192);
    CHECK(scene.pixelAt(160, 140) == 4);
    CHECK(scene.pixelAt(160, 110) == 10);
}

TEST_CASE("Planes draws only the pixels of a plane", "[render]") {
    // A ceiling with the shape of a diamond
    Scene scene;
    const std::size_t plane = scene.planes.reserve(scene.planes.find(Fixed::fromInt(100), "LIGHT", 0), //
                                                   {.first = 50, .last = 70});
    for (int i = 0; i <= 10; ++i) {
        scene.planes.add(plane, 50 + i, {.first = 40 - i, .last = 40 + i});
        scene.planes.add(plane, 70 - i, {.first = 40 - i, .last = 40 + i});
    }
    scene.planes.draw();

    int count = 0;
    for (int y = 0; y < View::kHeight; ++y) {
        for (int x = 0; x < View::kWidth; ++x) {
            const int distance = (x < 60 ? 60 - x : x - 60) + (y < 40 ? 40 - y : y - 40);
            count += (scene.pixelAt(x, y) != 0) == (distance <= 10) ? 1 : 0;
        }
    }
    CHECK(count == View::kWidth * View::kHeight);
}

TEST_CASE("Planes draws a sky that only moves when turning", "[render]") {
    for (const unsigned turn : {0U, 5U}) {
        Scene scene(Angle::fromRaw(turn << 22));
        const std::size_t sky = scene.planes.find(Fixed::fromInt(100), "F_SKY1", 0);
        scene.planes.add(scene.planes.reserve(sky, {.first = 160, .last = 161}), 160, {.first = 0, .last = 99});
        scene.planes.draw();
        CHECK(scene.pixelAt(160, 50) == 50 + static_cast<int>(turn));
        CHECK(scene.pixelAt(161, 50) == 0);
    }
}
