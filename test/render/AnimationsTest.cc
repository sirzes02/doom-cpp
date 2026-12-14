#include "render/Animations.h"

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>

using doom::render::AnimationNames;
using doom::render::Animations;
using doom::render::PictureNumbers;

TEST_CASE("Animations changes the pictures of a cycle every 8 tics", "[render]") {
    const PictureNumbers numbers = {{"WALL", 2}, {"ACID1", 3}, {"ACID2", 4}, {"ACID3", 5}, {"FLOOR", 6}};
    constexpr std::array kNames = {AnimationNames{.first = "LAVA1", .last = "LAVA4"}, // the WAD does not have it
                                   AnimationNames{.first = "ACID1", .last = "ACID3"}};
    Animations animations(numbers, kNames);
    const auto seen = [&] {
        std::vector<std::size_t> result;
        for (std::size_t number = 2; number <= 6; ++number) {
            result.push_back(animations.current(number));
        }
        return result;
    };

    CHECK(seen() == std::vector<std::size_t>{2, 3, 4, 5, 6}); // before the first tic
    animations.update(7);
    CHECK(seen() == std::vector<std::size_t>{2, 3, 4, 5, 6});
    animations.update(8);
    CHECK(seen() == std::vector<std::size_t>{2, 4, 5, 3, 6});
    animations.update(16);
    CHECK(seen() == std::vector<std::size_t>{2, 5, 3, 4, 6});
    animations.update(24);
    CHECK(seen() == std::vector<std::size_t>{2, 3, 4, 5, 6});
}

TEST_CASE("Animations can start with another picture", "[render]") {
    // Like in the original: 4 is not a multiple of 3
    const PictureNumbers numbers = {{"ACID1", 4}, {"ACID3", 6}};
    constexpr std::array kNames = {AnimationNames{.first = "ACID1", .last = "ACID3"}};
    Animations animations(numbers, kNames);
    animations.update(0);
    CHECK(animations.current(4) == 5);
    CHECK(animations.current(6) == 4);
}

TEST_CASE("Animations needs the end of each cycle", "[render]") {
    constexpr std::array kNames = {AnimationNames{.first = "ACID1", .last = "ACID3"}};
    CHECK_THROWS_AS(Animations({{"ACID1", 1}}, kNames), std::runtime_error);
    CHECK_THROWS_AS(Animations({{"ACID1", 1}, {"ACID3", 0}}, kNames), std::runtime_error);
}
