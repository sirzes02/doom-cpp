// Ported from linuxdoom-1.10/v_video.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "video/Screen.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

#include "wad/ByteOrder.h"

namespace doom::video {

namespace {

// patch_t: 4 numbers of 2 bytes, then the position of each column in 4 bytes
constexpr std::size_t kHeaderSize = 8;
constexpr std::size_t kColumnOffsetSize = 4;
// post_t: the mark that ends a column
constexpr int kLastPost = 0xff;

std::size_t pixelIndex(int x, int y) {
    return (static_cast<std::size_t>(y) * Screen::kWidth) + static_cast<std::size_t>(x);
}

std::uint8_t byteAt(std::span<const std::byte> data, std::size_t offset) {
    if (offset >= data.size()) {
        throw std::out_of_range("damaged patch");
    }

    return std::to_integer<std::uint8_t>(data[offset]);
}

} // namespace

PatchHeader readPatchHeader(std::span<const std::byte> patch) {
    return {
        .width = wad::readInt16(patch, 0),
        .height = wad::readInt16(patch, 2),
        .left = wad::readInt16(patch, 4),
        .top = wad::readInt16(patch, 6),
    };
}

void Screen::drawPatch(int x, int y, std::span<const std::byte> patch) {
    const PatchHeader header = readPatchHeader(patch);
    x -= header.left;
    y -= header.top;

    if (x < 0 || x + header.width > kWidth || y < 0 || y + header.height > kHeight) {
        return;
    }

    for (int column = 0; column < header.width; ++column) {
        const std::size_t entry = kHeaderSize + (static_cast<std::size_t>(column) * kColumnOffsetSize);
        drawColumn(x + column, y, patch, static_cast<std::size_t>(wad::readInt32(patch, entry)));
    }
}

void Screen::fillColumn(int x, int top, int bottom, std::uint8_t color) {
    for (int y = top; y <= bottom; ++y) {
        pixels_[pixelIndex(x, y)] = color;
    }
}

// A column is a list of posts, the runs of pixels that are not transparent: the row where it starts, how many pixels
// it has, an unused byte, the pixels and another unused byte.
void Screen::drawColumn(int x, int y, std::span<const std::byte> patch, std::size_t offset) {
    while (byteAt(patch, offset) != kLastPost) {
        const int top = byteAt(patch, offset);
        const int length = byteAt(patch, offset + 1);

        if (y + top + length > kHeight) {
            throw std::out_of_range("damaged patch");
        }

        for (int i = 0; i < length; ++i) {
            pixels_[pixelIndex(x, y + top + i)] = byteAt(patch, offset + 3 + static_cast<std::size_t>(i));
        }

        offset += static_cast<std::size_t>(length) + 4;
    }
}

} // namespace doom::video
