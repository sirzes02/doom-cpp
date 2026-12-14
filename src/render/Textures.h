// Ported from linuxdoom-1.10/r_data.h and r_data.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "math/Fixed.h"
#include "render/Animations.h"
#include "render/Posts.h"
#include "wad/WadFile.h"

namespace doom::render {

// The picture of a wall, ready to be drawn: stored column after column, because walls are drawn in columns.
class Texture {
public:
    // The rows that can be drawn of a column. The original reads this many without looking at the height of the
    // texture: in a shorter one, it goes on with whatever is next in memory, so it is not repeated well in a taller
    // wall.
    static constexpr std::size_t kRows = 128;
    using Column = std::span<const std::uint8_t, kRows>;

    // `pixels` has kRows for each column.
    Texture(int width, int height, std::vector<std::uint8_t> pixels, std::vector<std::vector<Post>> posts);

    math::Fixed height() const { return height_; }

    // Any number is good, also negative: the texture is repeated along the wall (R_GetColumn).
    Column column(int x) const;

    // The same column with its holes, for the textures that let see what is behind.
    std::span<const Post> posts(int x) const;

private:
    // Which of its columns is x
    std::size_t wrap(int x) const { return static_cast<std::size_t>(x & widthMask_); }

    int widthMask_;
    math::Fixed height_;
    std::vector<std::uint8_t> pixels_;
    std::vector<std::vector<Post>> posts_;
};

// All the textures of a WAD (R_InitTextures). The original makes each one when it is first seen, to save memory. Today
// they fit all at once.
class Textures {
public:
    // Throws std::runtime_error if a lump is missing, or std::out_of_range if it is damaged.
    explicit Textures(const wad::WadFile& wad);

    // Null for "-", which means no texture. Throws std::runtime_error if there is none with that name, in upper or
    // lower case.
    // If it is animated, it gives the one that is seen now.
    const Texture* find(std::string_view name) const;

    // Moves the animations to a tic.
    void update(int tic) { animations_.update(tic); }

private:
    void addLump(const wad::WadFile& wad, std::string_view lump);

    std::vector<Texture> textures_;
    std::map<std::string, std::size_t, std::less<>> numbers_;
    Animations animations_;
};

} // namespace doom::render
