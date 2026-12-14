#include "wad/WadFile.h"

#include <cstddef>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>

#include "support/MakeWad.h"

using doom::testsupport::makeWad;
using doom::wad::WadFile;

TEST_CASE("WadFile reads the directory", "[wad]") {
    const WadFile wad(makeWad({{"E1M1", ""}, {"VERTEXES", "abcd"}}));
    REQUIRE(wad.lumps().size() == 2);
    CHECK(wad.lumps()[0].name == "E1M1");
    CHECK(wad.lumps()[0].size == 0);
    CHECK(wad.lumps()[1].name == "VERTEXES");
    CHECK(wad.lumps()[1].size == 4);
}

TEST_CASE("WadFile gives the contents of a lump", "[wad]") {
    const WadFile wad(makeWad({{"FIRST", "ab"}, {"SECOND", "cd"}}));
    const auto data = wad.data(wad.lumps()[1]);
    REQUIRE(data.size() == 2);
    CHECK(data[0] == std::byte{'c'});
    CHECK(data[1] == std::byte{'d'});
    CHECK(wad.data("first")[0] == std::byte{'a'});
    CHECK_THROWS_AS(wad.data("THIRD"), std::runtime_error);
}

TEST_CASE("WadFile finds the last lump with a name, in any case", "[wad]") {
    const WadFile wad(makeWad({{"PLAYPAL", "old"}, {"DEMO1", ""}, {"PLAYPAL", "new"}}));
    CHECK(wad.find("playpal") == 2);
    CHECK(wad.find("DEMO1") == 1);
    CHECK_FALSE(wad.find("DEMO").has_value());
}

TEST_CASE("WadFile rejects files that are not a WAD", "[wad]") {
    CHECK_THROWS_AS(WadFile({}), std::runtime_error);

    auto bytes = makeWad({});
    bytes[0] = std::byte{'X'};
    CHECK_THROWS_AS(WadFile(bytes), std::runtime_error);

    CHECK_THROWS_AS(WadFile::open("does-not-exist.wad"), std::runtime_error);
}

TEST_CASE("WadFile rejects a damaged WAD", "[wad]") {
    auto bytes = makeWad({{"DEMO1", "abcd"}});

    auto cut = bytes;
    cut.pop_back(); // the directory does not fit
    CHECK_THROWS_AS(WadFile(cut), std::runtime_error);

    bytes[20] = std::byte{0xff}; // the size of DEMO1
    CHECK_THROWS_AS(WadFile(bytes), std::runtime_error);
}
