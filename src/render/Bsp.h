// Ported from linuxdoom-1.10/r_bsp.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "math/Fixed.h"
#include "wad/MapFormat.h"

namespace doom::render {

// Which side of the line of a node a point is on: 0 is the right and 1 the left (R_PointOnSide).
std::size_t sideOf(math::Fixed x, math::Fixed y, const wad::MapNode& node);

// The tree that cuts a map in two again and again, until each piece is a convex subsector.
class Bsp {
public:
    // Throws std::runtime_error if the tree is damaged.
    explicit Bsp(std::vector<wad::MapNode> nodes);

    // The number of the subsector where a point is (R_PointInSubsector).
    std::size_t subSectorAt(math::Fixed x, math::Fixed y) const;

    // Every subsector, from the nearest to the farthest from a point: none is hidden by one that comes later
    // (R_RenderBSPNode).
    std::vector<std::size_t> nearToFar(math::Fixed x, math::Fixed y) const;

private:
    void visit(std::uint16_t child, math::Fixed x, math::Fixed y, std::vector<std::size_t>& order) const;

    // The first cut is the last node. A map with a single subsector has none
    std::uint16_t root() const;

    std::vector<wad::MapNode> nodes_;
};

} // namespace doom::render
