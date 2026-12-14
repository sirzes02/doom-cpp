#include "render/Posts.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "support/MakeTextures.h"

using doom::render::Post;
using doom::render::readPosts;

namespace {

// The first column of a patch one column wide
std::vector<Post> readFirst(const std::string& patch) {
    constexpr std::size_t kStart = 12; // after the header and the place of the column
    return readPosts(std::as_bytes(std::span(patch)), kStart);
}

} // namespace

TEST_CASE("readPosts separates the runs of a column", "[render]") {
    const auto posts = readFirst(doom::testsupport::makePatch({"..ab...c"}, '.'));
    REQUIRE(posts.size() == 2);
    CHECK(posts[0].top == 2);
    CHECK(posts[0].pixels == std::vector<std::uint8_t>{'a', 'b'});
    CHECK(posts[1].top == 7);
    CHECK(posts[1].pixels == std::vector<std::uint8_t>{'c'});
    CHECK(readFirst(doom::testsupport::makePatch({"..."}, '.')).empty());
}

TEST_CASE("readPosts does not read out of a damaged patch", "[render]") {
    const std::string patch = doom::testsupport::makePatch({"abcd"});
    CHECK_THROWS_AS(readFirst(patch.substr(0, 12)), std::out_of_range);
    CHECK_THROWS_AS(readFirst(patch.substr(0, 17)), std::out_of_range);
    CHECK_THROWS_AS(readFirst(patch.substr(0, patch.size() - 1)), std::out_of_range); // without its end
}
