// Ported from linuxdoom-1.10/r_bsp.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Bsp.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "math/Fixed.h"
#include "wad/MapFormat.h"

namespace doom::render {

using math::Fixed;
using wad::MapBox;
using wad::MapNode;

namespace {

bool isSubSector(std::uint16_t child) {
    return (child & MapNode::kSubSector) != 0;
}

std::size_t subSectorNumber(std::uint16_t child) {
    return child & ~std::size_t{MapNode::kSubSector};
}

} // namespace

std::size_t sideOf(math::Fixed x, math::Fixed y, const wad::MapNode& node) {
    const Fixed nodeX = Fixed::fromInt(node.x);
    const Fixed nodeY = Fixed::fromInt(node.y);

    // Vertical and horizontal lines only need a comparison
    if (node.dx == 0) {
        const bool isLeft = x <= nodeX ? node.dy > 0 : node.dy < 0;

        return isLeft ? 1 : 0;
    }

    if (node.dy == 0) {
        const bool isLeft = y <= nodeY ? node.dx < 0 : node.dx > 0;

        return isLeft ? 1 : 0;
    }

    const Fixed dx = x - nodeX;
    const Fixed dy = y - nodeY;

    // If the two products below have different signs, the signs are enough and there is no need to multiply
    const bool leftIsNegative = (node.dy < 0) != (dx.raw() < 0);
    const bool rightIsNegative = (node.dx < 0) != (dy.raw() < 0);

    if (leftIsNegative != rightIsNegative) {
        return leftIsNegative ? 1 : 0;
    }

    const Fixed left = Fixed::fromRaw(node.dy) * dx;
    const Fixed right = dy * Fixed::fromRaw(node.dx);

    return right < left ? 0 : 1;
}

// The original has a table (checkcoord) with the corners for each of the 8 places around the box
std::optional<BoxEdges> edgesOf(const MapBox& box, Fixed x, Fixed y) {
    const Fixed top = Fixed::fromInt(box.top);
    const Fixed bottom = Fixed::fromInt(box.bottom);
    const Fixed left = Fixed::fromInt(box.left);
    const Fixed right = Fixed::fromInt(box.right);
    const bool isAbove = y >= top;
    const bool isBelow = y <= bottom && !isAbove;
    const bool isLeft = x <= left;
    const bool isRight = x >= right && !isLeft;

    if (!isAbove && !isBelow && !isLeft && !isRight) {
        return std::nullopt;
    }

    return BoxEdges{.leftX = isAbove || (isRight && !isBelow) ? right : left,
                    .leftY = isLeft || (isAbove && !isRight) ? top : bottom,
                    .rightX = isBelow || (isRight && !isAbove) ? right : left,
                    .rightY = isRight || (isAbove && !isLeft) ? top : bottom};
}

Bsp::Bsp(std::vector<MapNode> nodes) : nodes_(std::move(nodes)) {
    // A node always comes after its children. Checking it here makes sure that going down the tree ends
    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        for (const std::uint16_t child : nodes_[i].children) {
            if (!isSubSector(child) && child >= i) {
                throw std::runtime_error("damaged map: wrong BSP tree");
            }
        }
    }
}

std::size_t Bsp::subSectorAt(Fixed x, Fixed y) const {
    std::uint16_t child = root();

    while (!isSubSector(child)) {
        const MapNode& node = nodes_[child];
        child = node.children[sideOf(x, y, node)];
    }

    return subSectorNumber(child);
}

void Bsp::walk(Fixed x, Fixed y, const std::function<void(std::size_t)>& visit,
               const std::function<bool(const MapBox&)>& mayBeSeen) const {
    walkFrom(root(), x, y, visit, mayBeSeen);
}

void Bsp::walkFrom(std::uint16_t child, Fixed x, Fixed y, const std::function<void(std::size_t)>& visit,
                   const std::function<bool(const MapBox&)>& mayBeSeen) const {
    if (isSubSector(child)) {
        visit(subSectorNumber(child));

        return;
    }

    const MapNode& node = nodes_[child];
    const std::size_t near = sideOf(x, y, node);
    const std::size_t far = 1 - near;
    walkFrom(node.children[near], x, y, visit, mayBeSeen);

    if (mayBeSeen(node.boxes[far])) {
        walkFrom(node.children[far], x, y, visit, mayBeSeen);
    }
}

std::vector<std::size_t> Bsp::nearToFar(Fixed x, Fixed y) const {
    std::vector<std::size_t> order;
    walk(x, y, [&](std::size_t number) { order.push_back(number); }, [](const MapBox&) { return true; });

    return order;
}

std::uint16_t Bsp::root() const {
    return nodes_.empty() ? MapNode::kSubSector : static_cast<std::uint16_t>(nodes_.size() - 1);
}

} // namespace doom::render
