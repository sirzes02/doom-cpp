#include "render/Flats.h"

#include <stdexcept>

#include <catch2/catch_test_macros.hpp>

#include "support/MakeTextures.h"
#include "support/MakeWad.h"
#include "wad/WadFile.h"

using doom::render::Flats;
using doom::testsupport::makeTextures;
using doom::testsupport::makeWad;
using doom::testsupport::plainFlat;
using doom::wad::WadFile;

TEST_CASE("Flats finds a flat by its name", "[render]") {
    const Flats flats(WadFile(makeTextures({}, {}, {plainFlat("FLOOR1", 3), plainFlat("FLOOR2", 4)})));
    CHECK(flats.find("FLOOR1")[0] == 3);
    CHECK(flats.find("floor2")[4095] == 4);
    CHECK_THROWS_AS(flats.find("PNAMES"), std::runtime_error); // it is not between the marks
}

TEST_CASE("Flats needs its marks", "[render]") {
    CHECK_THROWS_AS(Flats(WadFile(makeWad({{"F_START", ""}}))), std::runtime_error);
    CHECK_THROWS_AS(Flats(WadFile(makeWad({{"F_END", ""}}))), std::runtime_error);
}
