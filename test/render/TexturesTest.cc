#include "render/Textures.h"

#include <cstddef>
#include <stdexcept>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "support/MakeTextures.h"
#include "support/MakeWad.h"
#include "wad/WadFile.h"

using doom::render::Texture;
using doom::render::Textures;
using doom::testsupport::makePatch;
using doom::testsupport::makeTexture;
using doom::testsupport::makeTextures;
using doom::testsupport::place;
using doom::wad::WadFile;

namespace {

Textures makeSome() {
    return Textures(
        WadFile(makeTextures({makePatch({"abcd", "efgh"}), makePatch({"1234"})},
                             {
                                 makeTexture("FIRST", 2, 4, {place(0)}),
                                 makeTexture("PLAIN", 2, 4, {place(0)}),
                                 makeTexture("PASTED", 2, 4, {place(0), place(1, 1, 2)}),
                                 makeTexture("CUT", 2, 4, {place(0), place(1, 0, -1)}),
                                 makeTexture("MOVED", 3, 4, {place(0, -1, 2), place(1, 1, 0), place(1, 2, 0)}),
                             })));
}

// The first pixels of a column
std::string textOf(const Texture* texture, int column, std::size_t size = 4) {
    REQUIRE(texture != nullptr);
    const auto pixels = texture->column(column).first(size);
    return {pixels.begin(), pixels.end()};
}

} // namespace

TEST_CASE("Textures finds a texture by its name", "[render]") {
    const Textures textures = makeSome();
    CHECK(textOf(textures.find("PLAIN"), 0) == "abcd");
    CHECK(textOf(textures.find("plain"), 1) == "efgh");
    CHECK(textures.find("PLAIN")->height() == doom::math::Fixed::fromInt(4));
    CHECK(textures.find("-") == nullptr);
    CHECK(textures.find("FIRST") == nullptr); // like in the original
    CHECK_THROWS_AS(textures.find("NOTHING"), std::runtime_error);
}

TEST_CASE("Texture is repeated to both sides", "[render]") {
    const Textures textures = makeSome();
    CHECK(textOf(textures.find("PLAIN"), 2) == "abcd");
    CHECK(textOf(textures.find("PLAIN"), 7) == "efgh");
    CHECK(textOf(textures.find("PLAIN"), -1) == "efgh");
    // Only a power of two can be repeated: of 3 columns, 2
    CHECK(textOf(textures.find("MOVED"), 2) == textOf(textures.find("MOVED"), 0));
}

TEST_CASE("Textures pastes a patch over another", "[render]") {
    const Textures textures = makeSome();
    CHECK(textOf(textures.find("PASTED"), 0) == "abcd");
    CHECK(textOf(textures.find("PASTED"), 1) == "ef12");
    // Over the top the last pixel is lost, not the first
    CHECK(textOf(textures.find("CUT"), 0) == "123d");
}

TEST_CASE("Textures does not move a column with a single patch", "[render]") {
    // MOVED puts its first patch 2 rows down, but the column is drawn from its start
    CHECK(textOf(makeSome().find("MOVED"), 0) == "efgh");
}

TEST_CASE("Textures goes on with what is next after a short column", "[render]") {
    const std::string text = textOf(makeSome().find("PLAIN"), 0, 12);
    CHECK(text.substr(0, 4) == "abcd");
    CHECK(text.substr(9, 3) == "efg"); // after the end of the column and the start of the next one
}

TEST_CASE("Textures needs its lumps", "[render]") {
    CHECK_THROWS_AS(Textures(WadFile(doom::testsupport::makeWad({}))), std::runtime_error);
    // A texture with a patch that is not in the list
    CHECK_THROWS_AS(Textures(WadFile(makeTextures({makePatch({"abcd"})}, {makeTexture("BAD", 1, 4, {place(7)})}))),
                    std::out_of_range);
    CHECK_THROWS_AS(Textures(WadFile(makeTextures({makePatch({"abcd"})}, {makeTexture("BAD", 0, 4, {})}))),
                    std::out_of_range);
    // A patch without the start of its columns
    CHECK_THROWS_AS(
        Textures(WadFile(makeTextures({makePatch({"abcd"}).substr(0, 8)}, {makeTexture("BAD", 1, 4, {place(0)})}))),
        std::out_of_range);
}

TEST_CASE("Texture knows its holes", "[render]") {
    const Textures textures(WadFile(makeTextures({makePatch({".ab.", "c..d"}, '.'), makePatch({"12"})},
                                                 {
                                                     makeTexture("FIRST", 2, 4, {place(0)}),
                                                     makeTexture("HOLES", 2, 4, {place(0, 0, 1)}),
                                                     makeTexture("PASTED", 2, 4, {place(0), place(1, 1, 2)}),
                                                 })));
    const Texture* holes = textures.find("HOLES");
    REQUIRE(holes->posts(0).size() == 1);
    CHECK(holes->posts(0)[0].top == 1); // a single patch does not move
    REQUIRE(holes->posts(3).size() == 2);
    CHECK(holes->posts(3)[1].top == 3);
    CHECK(holes->posts(3)[1].pixels.front() == 'd');

    // With two patches, the posts of both
    const auto pasted = textures.find("PASTED")->posts(1);
    REQUIRE(pasted.size() == 3);
    CHECK(pasted[2].top == 2);
    CHECK(pasted[2].pixels.front() == '1');
}

TEST_CASE("Textures changes the animated ones", "[render]") {
    Textures textures(WadFile(makeTextures({makePatch({"aaaa"}), makePatch({"bbbb"}), makePatch({"cccc"})},
                                           {
                                               makeTexture("FIRST", 1, 4, {place(0)}),
                                               makeTexture("PLAIN", 1, 4, {place(0)}),
                                               makeTexture("WALL", 1, 4, {place(0)}),
                                               makeTexture("SLADRIP1", 1, 4, {place(0)}),
                                               makeTexture("SLADRIP2", 1, 4, {place(1)}),
                                               makeTexture("SLADRIP3", 1, 4, {place(2)}),
                                           })));
    CHECK(textOf(textures.find("SLADRIP1"), 0) == "aaaa");
    textures.update(8);
    CHECK(textOf(textures.find("SLADRIP1"), 0) == "bbbb");
    CHECK(textOf(textures.find("SLADRIP3"), 0) == "aaaa");
    CHECK(textOf(textures.find("PLAIN"), 0) == "aaaa");
}
