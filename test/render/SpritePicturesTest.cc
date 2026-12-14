#include "render/SpritePictures.h"

#include <stdexcept>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "support/MakeTextures.h"
#include "support/MakeWad.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::render::SpritePictures;
using doom::testsupport::makeSprite;
using doom::testsupport::makeTextures;
using doom::testsupport::makeWad;
using doom::wad::WadFile;

namespace {

SpritePictures load(const std::string& name) {
    return SpritePictures(WadFile(makeTextures({}, {}, {}, {{.name = name, .patch = makeSprite({"a", "b"}, 1, 5)}})));
}

} // namespace

TEST_CASE("SpritePictures finds a picture with its place", "[render]") {
    const SpritePictures sprites = load("BAR1B0");
    const auto side = sprites.find("BAR1", 1, 0);
    CHECK_FALSE(side.isFlipped);
    CHECK(side.picture->width == Fixed::fromInt(2));
    CHECK(side.picture->left == Fixed::fromInt(1));
    CHECK(side.picture->top == Fixed::fromInt(5));
    CHECK(side.picture->columns[1][0].pixels.front() == 'b');

    // The rotation 0 is for all the sides
    CHECK(sprites.find("BAR1", 1, 7).picture == side.picture);
    CHECK_THROWS_AS(sprites.find("BAR1", 0, 0), std::runtime_error);
    CHECK_THROWS_AS(sprites.find("TROO", 1, 0), std::runtime_error);
}

TEST_CASE("SpritePictures uses a picture for two sides", "[render]") {
    const SpritePictures sprites = load("TROOA2A8");
    CHECK_FALSE(sprites.find("TROO", 0, 1).isFlipped);
    CHECK(sprites.find("TROO", 0, 7).isFlipped);
    CHECK(sprites.find("TROO", 0, 7).picture == sprites.find("TROO", 0, 1).picture);
    CHECK_THROWS_AS(sprites.find("TROO", 0, 0), std::runtime_error);
}

TEST_CASE("SpritePictures needs its marks and good names", "[render]") {
    CHECK_THROWS_AS(SpritePictures(WadFile(makeWad({{"S_START", ""}}))), std::runtime_error);
    CHECK_THROWS_AS(SpritePictures(WadFile(makeWad({{"S_END", ""}}))), std::runtime_error);
    CHECK_THROWS_AS(load("TROO"), std::runtime_error);
    CHECK_THROWS_AS(load("TROOA9"), std::runtime_error);
}
