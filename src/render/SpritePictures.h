// Ported from linuxdoom-1.10/r_defs.h, r_data.c and r_things.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "math/Fixed.h"
#include "render/Posts.h"
#include "wad/WadFile.h"

namespace doom::render {

// A picture of a thing.
struct SpritePicture {
    math::Fixed width;
    // Where the thing is in the picture: from its left edge, and how high the picture goes over it
    math::Fixed left;
    math::Fixed top;
    std::vector<std::vector<Post>> columns;
};

// A thing seen from one side. Many are the same picture as the opposite side, flipped.
struct SpriteSide {
    const SpritePicture* picture = nullptr;
    bool isFlipped = false;
};

// All the sprites of a WAD: the lumps between S_START and S_END (R_InitSpriteLumps and R_InitSpriteDefs).
class SpritePictures {
public:
    // Throws std::runtime_error if one of those two marks is missing or a name is wrong.
    explicit SpritePictures(const wad::WadFile& wad);

    // `sprite` has 4 letters, `frame` is 0 for A, and `rotation` goes from 0, its front, to 7, turning around it.
    // Throws std::runtime_error if there is none.
    SpriteSide find(std::string_view sprite, int frame, int rotation) const;

private:
    static constexpr std::size_t kRotations = 8;

    struct Side {
        std::size_t picture = 0;
        bool isFlipped = false;
    };
    using Sides = std::array<std::optional<Side>, kRotations>;

    void addSide(std::string_view sprite, std::string_view frameAndRotation, Side side);

    std::vector<SpritePicture> pictures_;
    std::map<std::string, Sides, std::less<>> frames_; // the sprite and the letter of the frame: "TROOA"
};

} // namespace doom::render
