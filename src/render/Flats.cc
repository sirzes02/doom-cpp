// Ported from linuxdoom-1.10/r_data.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Flats.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>

#include "wad/Names.h"
#include "wad/WadFile.h"

namespace doom::render {

Flats::Flats(const wad::WadFile& wad) {
    const auto start = wad.find("F_START");
    const auto end = wad.find("F_END");

    if (!start || !end) {
        throw std::runtime_error("the WAD has no flats");
    }

    for (std::size_t i = *start + 1; i < *end; ++i) {
        const wad::Lump& lump = wad.lumps()[i];

        // There are other marks in between, such as F1_START, without data
        if (lump.size == Flat{}.size()) {
            std::ranges::transform(wad.data(lump), flats_[lump.name].begin(),
                                   [](std::byte color) { return std::to_integer<std::uint8_t>(color); });
        }
    }
}

const Flat& Flats::find(std::string_view name) const {
    const auto found = flats_.find(wad::toUpper(name));

    if (found == flats_.end()) {
        throw std::runtime_error("flat not found: " + std::string(name));
    }

    return found->second;
}

} // namespace doom::render
