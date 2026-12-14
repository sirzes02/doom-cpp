// Ported from linuxdoom-1.10/p_maputl.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Trace.h"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "math/Fixed.h"
#include "play/BlockMap.h"
#include "play/Map.h"
#include "play/MapGeometry.h"

namespace doom::play {

using math::Fixed;

namespace {

constexpr Fixed kOne = Fixed::fromInt(1);

// A path, as where it starts and how far it goes (divline_t)
struct Path {
    Fixed x;
    Fixed y;
    Fixed lengthX;
    Fixed lengthY;
};

// To multiply two numbers without an overflow, at the price of some precision
Fixed shrink(Fixed value) {
    return Fixed::fromRaw(value.raw() >> 8);
}

// The same question as isBehind, but with a path (P_PointOnDivlineSide)
bool isBehindPath(const Path& path, Fixed x, Fixed y) {
    if (path.lengthX == Fixed{}) {
        return x <= path.x ? path.lengthY > Fixed{} : path.lengthY < Fixed{};
    }

    if (path.lengthY == Fixed{}) {
        return y <= path.y ? path.lengthX < Fixed{} : path.lengthX > Fixed{};
    }

    const Fixed dx = x - path.x;
    const Fixed dy = y - path.y;
    const bool isLeftNegative = (path.lengthY < Fixed{}) != (dx < Fixed{});
    const bool isRightNegative = (path.lengthX < Fixed{}) != (dy < Fixed{});

    // With different signs there is nothing to multiply
    if (isLeftNegative != isRightNegative) {
        return isLeftNegative;
    }

    return shrink(dy) * shrink(path.lengthX) >= shrink(path.lengthY) * shrink(dx);
}

// The start of PIT_AddLineIntercepts: if the ends of one are at different sides of the other
bool isCrossed(const Line& line, const Path& path) {
    constexpr Fixed kLong = Fixed::fromInt(16);

    // Each way is more precise with some lengths
    if (absolute(path.lengthX) > kLong || absolute(path.lengthY) > kLong) {
        return isBehindPath(path, line.start->x, line.start->y) != isBehindPath(path, line.end->x, line.end->y);
    }

    return isBehind(line, path.x, path.y) != isBehind(line, path.x + path.lengthX, path.y + path.lengthY);
}

// In which part of the path the line is, as if the line had no ends (P_InterceptVector)
Fixed fractionAt(const Path& path, const Line& line) {
    const Fixed lineX = line.end->x - line.start->x;
    const Fixed lineY = line.end->y - line.start->y;
    const Fixed denominator = (shrink(lineY) * path.lengthX) - (shrink(lineX) * path.lengthY);

    if (denominator == Fixed{}) {
        return {}; // they are parallel
    }

    const Fixed numerator = (shrink(line.start->x - path.x) * lineY) + (shrink(path.y - line.start->y) * lineX);

    return numerator / denominator;
}

// How a path goes from a column of blocks to the next one, or from a row to the next one
struct Steps {
    int direction = 0; // 1, -1, or 0 if it stays in the same one
    // Where it is in the other axis when it changes, in blocks and with a fraction, and how much that moves each time.
    // It has 64 bits because the last sum can go over 32. In the original it overflows, but then it is not used
    std::int64_t crossing = 0;
    std::int64_t slope = 0;

    // The positions start at the corner of the blocks
    Steps(Fixed start, Fixed end, Fixed otherStart, Fixed otherEnd) {
        constexpr int kShift = Fixed::kFractionBits + BlockMap::kBlockBits;
        constexpr Fixed kNever = Fixed::fromInt(256); // further than any block
        const int first = start.raw() >> kShift;
        const int last = end.raw() >> kShift;
        const Fixed inBlock = Fixed::fromRaw((start.raw() >> BlockMap::kBlockBits) & (kOne.raw() - 1));
        Fixed untilNext = kOne;
        Fixed step = kNever;

        if (first != last) {
            direction = last > first ? 1 : -1;
            untilNext = last > first ? kOne - inBlock : inBlock;
            step = (otherEnd - otherStart) / absolute(end - start);
        }

        slope = step.raw();
        crossing = std::int64_t{otherStart.raw() >> BlockMap::kBlockBits} + (untilNext * step).raw();
    }

    // If it is time to change, being in this block of the other axis
    bool isNow(int other) const { return (crossing >> Fixed::kFractionBits) == other; }
};

// Goes over the blocks that a path touches, in order
template <typename Visit> void visitBlocks(const BlockMap& blocks, const Path& path, Visit visit) {
    constexpr int kMostBlocks = 64; // it could miss the last one, because of the rounding
    const Fixed startX = path.x - blocks.originX();
    const Fixed startY = path.y - blocks.originY();
    const Fixed endX = startX + path.lengthX;
    const Fixed endY = startY + path.lengthY;
    Steps columns(startX, endX, startY, endY);
    Steps rows(startY, endY, startX, endX);
    int column = blocks.columnOf(path.x);
    int row = blocks.rowOf(path.y);
    const int lastColumn = blocks.columnOf(path.x + path.lengthX);
    const int lastRow = blocks.rowOf(path.y + path.lengthY);

    for (int i = 0; i < kMostBlocks; ++i) {
        visit(column, row);

        if (column == lastColumn && row == lastRow) {
            return;
        }

        if (columns.isNow(row)) {
            columns.crossing += columns.slope;
            column += columns.direction;
        } else if (rows.isNow(column)) {
            rows.crossing += rows.slope;
            row += rows.direction;
        }
    }
}

// A position that is not just at the edge of two blocks
Fixed awayFromEdge(Fixed position, Fixed origin) {
    constexpr int kInBlock = (kOne.raw() << BlockMap::kBlockBits) - 1;

    return ((position - origin).raw() & kInBlock) == 0 ? position + kOne : position;
}

} // namespace

std::vector<LineHit> linesOnPath(const BlockMap& blocks, Fixed startX, Fixed startY, Fixed endX, Fixed endY) {
    const Fixed x = awayFromEdge(startX, blocks.originX());
    const Fixed y = awayFromEdge(startY, blocks.originY());
    const Path path{.x = x, .y = y, .lengthX = endX - x, .lengthY = endY - y};
    std::vector<LineHit> hits;

    visitBlocks(blocks, path, [&](int column, int row) {
        for (const Line* line : blocks.linesAt(column, row)) {
            // It may be in several blocks
            if (!isCrossed(*line, path) || std::ranges::find(hits, line, &LineHit::line) != hits.end()) {
                continue;
            }

            const Fixed fraction = fractionAt(path, *line);

            if (fraction >= Fixed{} && fraction <= kOne) {
                hits.push_back({.fraction = fraction, .line = line});
            }
        }
    });

    // With the same distance, the one that was found first
    std::ranges::stable_sort(hits, {}, &LineHit::fraction);

    return hits;
}

} // namespace doom::play
