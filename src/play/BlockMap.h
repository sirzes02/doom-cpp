// Ported from linuxdoom-1.10/p_setup.c and p_maputl.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "math/Fixed.h"

namespace doom::play {

struct MapObject;

struct Line;

// The map divided in square blocks of 128 units, with the lines that go through each one (the lump BLOCKMAP). To know
// what something hits, it is enough to look at the blocks it is in, and not at the hundreds of lines of the map.
class BlockMap {
public:
    static constexpr int kBlockBits = 7; // 2^7 is 128 units

    BlockMap() = default;

    // Throws std::out_of_range if the lump is damaged or has a line that does not exist (P_LoadBlockMap).
    BlockMap(std::span<const std::byte> data, std::span<Line> lines);

    // The block where a point is. It can be out of the map, also with a negative number.
    int columnOf(math::Fixed x) const { return (x - originX_).raw() >> kBlockShift; }
    int rowOf(math::Fixed y) const { return (y - originY_).raw() >> kBlockShift; }

    // The corner at the south west, where the first block starts.
    math::Fixed originX() const { return originX_; }
    math::Fixed originY() const { return originY_; }

    // The lines of a block, or none if it is out of the map. A long line is in several blocks (P_BlockLinesIterator).
    std::span<Line* const> linesAt(int column, int row) const;

    // The things whose center is in a block, in the order they came into it (P_BlockThingsIterator).
    std::span<MapObject* const> objectsAt(int column, int row) const;

    // Puts a thing in the block where it is, and takes it out. Out of the map, there is no block.
    void add(MapObject& object);
    void remove(MapObject& object);

private:
    struct Block {
        std::vector<Line*> lines;
        std::vector<MapObject*> objects;
    };

    // The position of a block in `blocks_`, or nothing if it is out of the map.
    std::optional<std::size_t> indexOf(int column, int row) const;

    static constexpr int kBlockShift = math::Fixed::kFractionBits + kBlockBits;

    math::Fixed originX_; // the corner at the south west
    math::Fixed originY_;
    int columns_ = 0;
    int rows_ = 0;
    std::vector<Block> blocks_; // row after row
};

} // namespace doom::play
