#include "app/Arguments.h"

#include <array>

#include <catch2/catch_test_macros.hpp>

using doom::app::Arguments;

TEST_CASE("Arguments finds a name in upper or lower case", "[app]") {
    const std::array argv = {"doom", "-NoMonsters"};
    const Arguments arguments(argv);
    CHECK(arguments.has("-nomonsters"));
    CHECK_FALSE(arguments.has("-fast"));
    CHECK_FALSE(arguments.has("-nomonster"));
}

TEST_CASE("Arguments ignores the program's name", "[app]") {
    const std::array argv = {"doom"};
    CHECK_FALSE(Arguments(argv).has("doom"));
}

TEST_CASE("Arguments gives the value after a name", "[app]") {
    const std::array argv = {"doom", "-skill", "4", "-warp"};
    const Arguments arguments(argv);
    CHECK(arguments.valueAfter("-skill") == "4");
    CHECK_FALSE(arguments.valueAfter("-warp").has_value());
    CHECK_FALSE(arguments.valueAfter("-episode").has_value());
}
