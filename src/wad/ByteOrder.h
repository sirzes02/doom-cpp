// Ported from linuxdoom-1.10/m_swap.h and m_swap.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace doom::wad {

// Read a number stored in little-endian order, lowest byte first, as WAD files do (SHORT and LONG). They work on any
// computer and at any offset. They throw std::out_of_range if the number is not entirely inside `data`.
std::int16_t readInt16(std::span<const std::byte> data, std::size_t offset);
std::int32_t readInt32(std::span<const std::byte> data, std::size_t offset);
// Reads a text of up to `size` characters, such as the name of a lump: a shorter one is filled with zeros. It has to be
// inside `data`.
std::string readText(std::span<const std::byte> data, std::size_t offset, std::size_t size);

} // namespace doom::wad
