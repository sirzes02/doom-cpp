// Ported from linuxdoom-1.10/r_data.h and r_data.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "render/Animations.h"
#include "wad/WadFile.h"

namespace doom::render {

// The picture of a floor or a ceiling: 64x64 pixels row by row, without header.
using Flat = std::array<std::uint8_t, std::size_t{64} * 64>;

// All the flats of a WAD: the lumps between F_START and F_END (R_InitFlats).
class Flats {
public:
    // Throws std::runtime_error if one of those two marks is missing.
    explicit Flats(const wad::WadFile& wad);

    // Throws std::runtime_error if there is none with that name, in upper or lower case.
    // If it is animated, it gives the one that is seen now.
    const Flat& find(std::string_view name) const;

    // Moves the animations to a tic.
    void update(int tic) { animations_.update(tic); }

private:
    std::vector<Flat> flats_; // also the marks in between, to have the same numbers as the original
    PictureNumbers numbers_;
    Animations animations_;
};

} // namespace doom::render
