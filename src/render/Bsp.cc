// Ported from linuxdoom-1.10/r_bsp.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Bsp.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "math/Fixed.h"
#include "wad/MapFormat.h"

namespace doom::render {

using math::Fixed;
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

std::vector<std::size_t> Bsp::nearToFar(Fixed x, Fixed y) const {
    std::vector<std::size_t> order;
    visit(root(), x, y, order);

    return order;
}

void Bsp::visit(std::uint16_t child, Fixed x, Fixed y, std::vector<std::size_t>& order) const {
    if (isSubSector(child)) {
        order.push_back(subSectorNumber(child));

        return;
    }

    const MapNode& node = nodes_[child];
    const std::size_t side = sideOf(x, y, node);
    visit(node.children[side], x, y, order);
    // The original skips this half when it is out of the player's view. That comes with the view
    visit(node.children[1 - side], x, y, order);
}

std::uint16_t Bsp::root() const {
    return nodes_.empty() ? MapNode::kSubSector : static_cast<std::uint16_t>(nodes_.size() - 1);
}

} // namespace doom::render
