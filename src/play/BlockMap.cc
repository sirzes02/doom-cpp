// Ported from linuxdoom-1.10/p_setup.c and p_maputl.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/BlockMap.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

#include "math/Fixed.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "wad/ByteOrder.h"

namespace doom::play {

BlockMap::BlockMap(std::span<const std::byte> data, std::span<Line> lines) {
    constexpr std::size_t kHeader = 4;
    // The whole lump is made of numbers of 2 bytes, and the positions in it are also counted in numbers
    const auto numberAt = [&](std::size_t position) { return wad::readInt16(data, position * 2); };

    originX_ = math::Fixed::fromInt(numberAt(0));
    originY_ = math::Fixed::fromInt(numberAt(1));
    columns_ = numberAt(2);
    rows_ = numberAt(3);

    if (columns_ < 0 || rows_ < 0) {
        throw std::out_of_range("damaged block map");
    }

    blocks_.resize(static_cast<std::size_t>(columns_) * static_cast<std::size_t>(rows_));

    for (std::size_t i = 0; i < blocks_.size(); ++i) {
        // The original reads it with a sign, so it gets lost in the largest maps. Here they work
        std::size_t position = static_cast<std::uint16_t>(numberAt(kHeader + i));

        // All the lists start with a 0 that means nothing. The original takes it for the line 0, and so do we
        for (std::int16_t number = numberAt(position); number != -1; number = numberAt(++position)) {
            const auto index = static_cast<std::uint16_t>(number);

            if (index >= lines.size()) {
                throw std::out_of_range("damaged block map");
            }

            blocks_[i].lines.push_back(&lines[index]);
        }
    }
}

std::optional<std::size_t> BlockMap::indexOf(int column, int row) const {
    if (column < 0 || row < 0 || column >= columns_ || row >= rows_) {
        return std::nullopt;
    }

    return (static_cast<std::size_t>(row) * static_cast<std::size_t>(columns_)) + static_cast<std::size_t>(column);
}

std::span<Line* const> BlockMap::linesAt(int column, int row) const {
    const auto index = indexOf(column, row);

    return index ? std::span<Line* const>(blocks_[*index].lines) : std::span<Line* const>();
}

std::span<MapObject* const> BlockMap::objectsAt(int column, int row) const {
    const auto index = indexOf(column, row);

    return index ? std::span<MapObject* const>(blocks_[*index].objects) : std::span<MapObject* const>();
}

void BlockMap::add(MapObject& object) {
    if (const auto index = indexOf(columnOf(object.x), rowOf(object.y))) {
        blocks_[*index].objects.push_back(&object);
    }
}

void BlockMap::remove(MapObject& object) {
    if (const auto index = indexOf(columnOf(object.x), rowOf(object.y))) {
        std::erase(blocks_[*index].objects, &object);
    }
}

} // namespace doom::play
