// Ported from linuxdoom-1.10/p_spec.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Animations.h"

#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>

namespace doom::render {

Animations::Animations(const PictureNumbers& numbers, std::span<const AnimationNames> names) {
    for (const auto& [first, last] : names) {
        const auto start = numbers.find(first);
        const auto end = numbers.find(last);

        if (start == numbers.end()) {
            continue;
        }

        if (end == numbers.end() || end->second <= start->second) {
            throw std::runtime_error("wrong animation from " + std::string(first) + " to " + std::string(last));
        }

        cycles_.push_back({.first = start->second, .size = end->second - start->second + 1});
    }
}

std::size_t Animations::current(std::size_t number) const {
    constexpr int kTicsPerPicture = 8;

    if (!tic_) {
        return number;
    }

    const auto steps = static_cast<std::size_t>(*tic_ / kTicsPerPicture);

    for (const Cycle& cycle : cycles_) {
        if (number >= cycle.first && number < cycle.first + cycle.size) {
            // The original adds the whole number, not its place in the cycle. So a cycle may not start with its first
            // picture, but all of them go round the same
            return cycle.first + ((steps + number) % cycle.size);
        }
    }

    return number;
}

} // namespace doom::render
