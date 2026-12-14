// Ported from linuxdoom-1.10/r_bsp.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include "math/Fixed.h"
#include "wad/MapFormat.h"

namespace doom::render {

// Which side of the line of a node a point is on: 0 is the right and 1 the left (R_PointOnSide).
std::size_t sideOf(math::Fixed x, math::Fixed y, const wad::MapNode& node);

// The two corners of a box that are seen at its left and at its right.
struct BoxEdges {
    math::Fixed leftX;
    math::Fixed leftY;
    math::Fixed rightX;
    math::Fixed rightY;
};

// Nothing if the point they are seen from is in the box (the first part of R_CheckBBox).
std::optional<BoxEdges> edgesOf(const wad::MapBox& box, math::Fixed x, math::Fixed y);

// The tree that cuts a map in two again and again, until each piece is a convex subsector.
class Bsp {
public:
    // Throws std::runtime_error if the tree is damaged.
    explicit Bsp(std::vector<wad::MapNode> nodes);

    // The number of the subsector where a point is (R_PointInSubsector).
    std::size_t subSectorAt(math::Fixed x, math::Fixed y) const;

    // Goes through the subsectors from the nearest to the farthest from a point: none is hidden by one that comes later
    // (R_RenderBSPNode). It calls `visit` with the number of each one. At each cut, when the near half is done, it
    // asks `mayBeSeen` about the box of the far one, and skips all of it if the answer is no.
    void walk(math::Fixed x, math::Fixed y, const std::function<void(std::size_t)>& visit,
              const std::function<bool(const wad::MapBox&)>& mayBeSeen) const;

    // All of them, in the same order.
    std::vector<std::size_t> nearToFar(math::Fixed x, math::Fixed y) const;

private:
    void walkFrom(std::uint16_t child, math::Fixed x, math::Fixed y, const std::function<void(std::size_t)>& visit,
                  const std::function<bool(const wad::MapBox&)>& mayBeSeen) const;

    // The first cut is the last node. A map with a single subsector has none
    std::uint16_t root() const;

    std::vector<wad::MapNode> nodes_;
};

} // namespace doom::render
