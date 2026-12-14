// Ported from linuxdoom-1.10/m_swap.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "wad/ByteOrder.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>

namespace doom::wad {

namespace {

// `size` bytes as one number: each byte goes 8 bits above the one before it
std::uint32_t readLittleEndian(std::span<const std::byte> data, std::size_t offset, std::size_t size) {
    if (offset > data.size() || size > data.size() - offset) {
        throw std::out_of_range("number outside the data");
    }

    std::uint32_t value = 0;

    for (std::size_t i = 0; i < size; ++i) {
        value |= std::to_integer<std::uint32_t>(data[offset + i]) << (8 * i);
    }

    return value;
}

} // namespace

std::int16_t readInt16(std::span<const std::byte> data, std::size_t offset) {
    return static_cast<std::int16_t>(readLittleEndian(data, offset, 2));
}

std::int32_t readInt32(std::span<const std::byte> data, std::size_t offset) {
    return static_cast<std::int32_t>(readLittleEndian(data, offset, 4));
}

// Text of up to `size` characters: a shorter one is filled with zeros
std::string readText(std::span<const std::byte> data, std::size_t offset, std::size_t size) {
    std::string text;

    for (const std::byte letter : data.subspan(offset, size)) {
        if (letter == std::byte{0}) {
            break;
        }

        text.push_back(std::to_integer<char>(letter));
    }

    return text;
}

} // namespace doom::wad
