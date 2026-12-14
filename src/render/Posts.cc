// Ported from linuxdoom-1.10/r_defs.h (post_t) and r_things.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Posts.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace doom::render {

namespace {

constexpr int kLastPost = 0xff;
constexpr std::size_t kPostHeaderSize = 3; // the row, the length and an unused byte

int byteAt(std::span<const std::byte> patch, std::size_t offset) {
    if (offset >= patch.size()) {
        throw std::out_of_range("damaged patch");
    }

    return std::to_integer<int>(patch[offset]);
}

} // namespace

std::vector<Post> readPosts(std::span<const std::byte> patch, std::size_t offset) {
    std::vector<Post> posts;

    while (byteAt(patch, offset) != kLastPost) {
        const auto length = static_cast<std::size_t>(byteAt(patch, offset + 1));
        const std::size_t start = offset + kPostHeaderSize;

        if (start + length > patch.size()) {
            throw std::out_of_range("damaged patch");
        }

        Post post{.top = byteAt(patch, offset), .pixels = std::vector<std::uint8_t>(length)};
        std::ranges::transform(patch.subspan(start, length), post.pixels.begin(),
                               [](std::byte color) { return std::to_integer<std::uint8_t>(color); });
        posts.push_back(std::move(post));
        offset = start + length + 1; // and another unused byte
    }

    return posts;
}

} // namespace doom::render
