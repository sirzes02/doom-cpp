// Ported from linuxdoom-1.10/r_data.h and r_data.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>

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
    const Flat& find(std::string_view name) const;

private:
    std::map<std::string, Flat, std::less<>> flats_;
};

} // namespace doom::render
