// Ported from linuxdoom-1.10/doomdata.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "wad/WadFile.h"

namespace doom::wad {

// A map is an empty lump with its name, such as E1M1, followed by these lumps, always in this order.
enum class MapLump : std::uint8_t {
    Label,
    Things,
    LineDefs,
    SideDefs,
    Vertexes,
    Segs,
    SubSectors,
    Nodes,
    Sectors,
    Reject,
    BlockMap,
};

// The contents of one lump of a map. Throws std::runtime_error if the WAD does not have it.
std::span<const std::byte> findMapLump(const WadFile& wad, std::string_view map, MapLump lump);

// A point of the map (mapvertex_t). For scale, the player is 32 units wide.
struct MapVertex {
    std::int16_t x = 0;
    std::int16_t y = 0;
};

// A line of the map, between two vertexes (maplinedef_t): a wall, a step or the edge of something that moves.
struct MapLineDef {
    // ML_TWOSIDED: there is floor on both sides, so it is not a solid wall
    static constexpr std::uint16_t kTwoSided = 4;

    std::uint16_t start = 0;
    std::uint16_t end = 0;
    std::uint16_t flags = 0;
    std::int16_t special = 0; // what it does: open a door, end the level...
    std::int16_t tag = 0;     // the sectors it does it to
    std::array<std::int16_t, 2> sides = {-1, -1};

    bool isTwoSided() const { return (flags & kTwoSided) != 0; };
};

std::vector<MapVertex> readVertexes(std::span<const std::byte> data);
std::vector<MapLineDef> readLineDefs(std::span<const std::byte> data);

} // namespace doom::wad
