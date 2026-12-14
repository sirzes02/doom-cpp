// Ported from linuxdoom-1.10/r_defs.h (post_t)
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace doom::render {

// A run of pixels of a column without holes. Between two of them, what is behind can be seen.
struct Post {
    int top = 0; // the row of its first pixel
    std::vector<std::uint8_t> pixels;
};

// The posts of the column that starts at `offset` of a patch. Throws std::out_of_range if it is damaged.
std::vector<Post> readPosts(std::span<const std::byte> patch, std::size_t offset);

} // namespace doom::render
