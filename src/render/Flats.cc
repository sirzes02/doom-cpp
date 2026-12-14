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

namespace {

// The flats of the two versions of Doom that change (animdefs)
constexpr std::array kAnimations = {
    AnimationNames{.first = "NUKAGE1", .last = "NUKAGE3"}, AnimationNames{.first = "FWATER1", .last = "FWATER4"},
    AnimationNames{.first = "SWATER1", .last = "SWATER4"}, AnimationNames{.first = "LAVA1", .last = "LAVA4"},
    AnimationNames{.first = "BLOOD1", .last = "BLOOD3"},   AnimationNames{.first = "RROCK05", .last = "RROCK08"},
    AnimationNames{.first = "SLIME01", .last = "SLIME04"}, AnimationNames{.first = "SLIME05", .last = "SLIME08"},
    AnimationNames{.first = "SLIME09", .last = "SLIME12"},
};

} // namespace

Flats::Flats(const wad::WadFile& wad) {
    const auto start = wad.find("F_START");
    const auto end = wad.find("F_END");

    if (!start || !end) {
        throw std::runtime_error("the WAD has no flats");
    }

    for (std::size_t i = *start + 1; i < *end; ++i) {
        const wad::Lump& lump = wad.lumps()[i];
        Flat& flat = flats_.emplace_back();

        // There are other marks in between, such as F1_START, without data
        if (lump.size == flat.size()) {
            std::ranges::transform(wad.data(lump), flat.begin(),
                                   [](std::byte color) { return std::to_integer<std::uint8_t>(color); });
            numbers_.insert_or_assign(lump.name, flats_.size() - 1);
        }
    }

    animations_ = Animations(numbers_, kAnimations);
}

const Flat& Flats::find(std::string_view name) const {
    const auto found = numbers_.find(wad::toUpper(name));

    if (found == numbers_.end()) {
        throw std::runtime_error("flat not found: " + std::string(name));
    }

    return flats_[animations_.current(found->second)];
}

} // namespace doom::render
