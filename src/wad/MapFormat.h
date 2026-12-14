// Ported from linuxdoom-1.10/doomdata.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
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

// One of the two faces of a line (mapsidedef_t): its textures and the sector in front of it. A texture called "-" is
// none.
struct MapSideDef {
    std::int16_t textureOffset = 0; // how far the textures are moved to the left
    std::int16_t rowOffset = 0;     // and up
    std::string topTexture;
    std::string bottomTexture;
    std::string middleTexture;
    std::uint16_t sector = 0;
};

// A part of the map with the same floor, ceiling and light (mapsector_t). It can have any shape.
struct MapSector {
    std::int16_t floorHeight = 0;
    std::int16_t ceilingHeight = 0;
    std::string floorPicture;
    std::string ceilingPicture;
    std::int16_t lightLevel = 0; // from 0, dark, to 255
    std::int16_t special = 0;    // what it does: blink, hurt, be a secret...
    std::int16_t tag = 0;        // the lines with the same number act on it
};

// A thing placed on the map (mapthing_t): a monster, an item, a lamp... or where a player starts.
struct MapThing {
    static constexpr std::int16_t kPlayer1Start = 1;

    std::int16_t x = 0;
    std::int16_t y = 0;
    std::int16_t angle = 0; // in degrees: 0 is east and 90 is north
    std::int16_t type = 0;
    std::int16_t options = 0; // the skill levels it appears in
};

// A piece of a line (mapseg_t). The tool that made the BSP cut the lines that crossed several subsectors.
struct MapSeg {
    std::uint16_t start = 0;
    std::uint16_t end = 0;
    std::int16_t angle = 0; // the 16 high bits of a math::Angle
    std::uint16_t line = 0;
    std::int16_t side = 0;   // which side of the line it is: 0 or 1
    std::int16_t offset = 0; // from the start of the line to the start of the piece
};

// A convex piece of the map (mapsubsector_t): `segCount` segs in a row, from `firstSeg`.
struct MapSubSector {
    std::uint16_t segCount = 0;
    std::uint16_t firstSeg = 0;
};

// A rectangle around a part of the map.
struct MapBox {
    std::int16_t top = 0;
    std::int16_t bottom = 0;
    std::int16_t left = 0;
    std::int16_t right = 0;
};

// A cut of the map in two by a straight line (mapnode_t): it goes through (x, y) in the direction (dx, dy).
struct MapNode {
    // NF_SUBSECTOR: with this bit, a child is the number of a subsector and not of another node
    static constexpr std::uint16_t kSubSector = 0x8000;

    std::int16_t x = 0;
    std::int16_t y = 0;
    std::int16_t dx = 0;
    std::int16_t dy = 0;
    // What is at each side of the line: 0 is its right and 1 its left
    std::array<MapBox, 2> boxes{}; // top, bottom, left and right
    std::array<std::uint16_t, 2> children{};
};

std::vector<MapVertex> readVertexes(std::span<const std::byte> data);
std::vector<MapLineDef> readLineDefs(std::span<const std::byte> data);
std::vector<MapSideDef> readSideDefs(std::span<const std::byte> data);
std::vector<MapSector> readSectors(std::span<const std::byte> data);
std::vector<MapThing> readThings(std::span<const std::byte> data);
std::vector<MapSeg> readSegs(std::span<const std::byte> data);
std::vector<MapSubSector> readSubSectors(std::span<const std::byte> data);
std::vector<MapNode> readNodes(std::span<const std::byte> data);

} // namespace doom::wad
