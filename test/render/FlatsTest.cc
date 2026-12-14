#include "render/Flats.h"

#include <cstddef>
#include <stdexcept>
#include <string>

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

TEST_CASE("Flats changes the animated ones", "[render]") {
    Flats flats(WadFile(makeTextures(
        {}, {}, {plainFlat("NUKAGE1", 1), plainFlat("NUKAGE2", 2), plainFlat("NUKAGE3", 3), plainFlat("FLOOR1", 4)})));
    CHECK(flats.find("NUKAGE1")[0] == 1);
    flats.update(8);
    CHECK(flats.find("NUKAGE1")[0] == 2);
    CHECK(flats.find("NUKAGE3")[0] == 1);
    CHECK(flats.find("FLOOR1")[0] == 4);
}

TEST_CASE("Flats counts the marks in between", "[render]") {
    const std::string one(std::size_t{64} * 64, 1);
    const std::string two(std::size_t{64} * 64, 2);
    const std::string three(std::size_t{64} * 64, 3);
    Flats flats(WadFile(makeWad(
        {{"F_START", ""}, {"F1_START", ""}, {"NUKAGE1", one}, {"NUKAGE2", two}, {"NUKAGE3", three}, {"F_END", ""}})));
    CHECK_THROWS_AS(flats.find("F1_START"), std::runtime_error);
    // With the mark, the first flat is the number 1: the cycle starts with the second one
    flats.update(0);
    CHECK(flats.find("NUKAGE1")[0] == 2);
}
