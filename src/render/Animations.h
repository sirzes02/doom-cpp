// Ported from linuxdoom-1.10/p_spec.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace doom::render {

// The number of each picture, in the order of the WAD.
using PictureNumbers = std::map<std::string, std::size_t, std::less<>>;

// The pictures that are always changing, such as the acid: all the ones between two of them (animdef_t).
struct AnimationNames {
    std::string_view first;
    std::string_view last;
};

// Says which picture is seen instead of each one. Nothing is copied: only the numbers change.
class Animations {
public:
    Animations() = default;

    // The ones that the WAD does not have are ignored: each episode has its own (P_InitPicAnims). Throws
    // std::runtime_error if one does not have an end after its start.
    Animations(const PictureNumbers& numbers, std::span<const AnimationNames> names);

    // `tic` is the number of the tic, from 0 (P_UpdateSpecials).
    void update(int tic) { tic_ = tic; }

    // What is seen now instead of a picture: itself, if it does not change (flattranslation and texturetranslation).
    std::size_t current(std::size_t number) const;

private:
    struct Cycle {
        std::size_t first = 0;
        std::size_t size = 0;
    };

    std::vector<Cycle> cycles_;
    std::optional<int> tic_; // until the first tic, nothing changes
};

} // namespace doom::render
