#include "render/ColumnClipper.h"

#include <catch2/catch_test_macros.hpp>

using doom::render::ColumnClipper;

TEST_CASE("ColumnClipper gives the parts that nothing covers yet", "[render]") {
    ColumnClipper clipper;
    CHECK(clipper.visibleParts({.first = 10, .last = 20}).size() == 1);

    clipper.cover({.first = 10, .last = 20});
    clipper.cover({.first = 30, .last = 40});
    CHECK(clipper.visibleParts({.first = 12, .last = 20}).empty());

    const auto parts = clipper.visibleParts({.first = 5, .last = 50});
    REQUIRE(parts.size() == 3);
    CHECK(parts[0].first == 5);
    CHECK(parts[0].last == 9);
    CHECK(parts[1].first == 21);
    CHECK(parts[1].last == 29);
    CHECK(parts[2].first == 41);
    CHECK(parts[2].last == 50);
}
