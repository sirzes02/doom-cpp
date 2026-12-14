// Ported from linuxdoom-1.10/doomdata.h and p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "wad/MapFormat.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "wad/ByteOrder.h"
#include "wad/WadFile.h"

namespace doom::wad {

namespace {

constexpr std::size_t kVertexSize = 4;
constexpr std::size_t kLineDefSize = 14;
constexpr std::size_t kThingSize = 10;
constexpr std::size_t kSegSize = 12;
constexpr std::size_t kSubSectorSize = 4;
constexpr std::size_t kNodeSize = 28;

std::uint16_t readUint16(std::span<const std::byte> data, std::size_t offset) {
    return static_cast<std::uint16_t>(readInt16(data, offset));
}

} // namespace

std::span<const std::byte> findMapLump(const WadFile& wad, std::string_view map, MapLump lump) {
    const auto label = wad.find(map);

    if (!label) {
        throw std::runtime_error("map not found: " + std::string(map));
    }

    const std::size_t index = *label + static_cast<std::size_t>(lump);

    if (index >= wad.lumps().size()) {
        throw std::runtime_error("incomplete map: " + std::string(map));
    }

    return wad.data(wad.lumps()[index]);
}

std::vector<MapVertex> readVertexes(std::span<const std::byte> data) {
    std::vector<MapVertex> vertexes;

    for (std::size_t offset = 0; offset + kVertexSize <= data.size(); offset += kVertexSize) {
        vertexes.push_back({.x = readInt16(data, offset), .y = readInt16(data, offset + 2)});
    }

    return vertexes;
}

std::vector<MapLineDef> readLineDefs(std::span<const std::byte> data) {
    std::vector<MapLineDef> lines;

    for (std::size_t offset = 0; offset + kLineDefSize <= data.size(); offset += kLineDefSize) {
        lines.push_back({.start = readUint16(data, offset),
                         .end = readUint16(data, offset + 2),
                         .flags = readUint16(data, offset + 4),
                         .special = readInt16(data, offset + 6),
                         .tag = readInt16(data, offset + 8),
                         .sides = {readInt16(data, offset + 10), readInt16(data, offset + 12)}});
    }

    return lines;
}

std::vector<MapThing> readThings(std::span<const std::byte> data) {
    std::vector<MapThing> things;

    for (std::size_t offset = 0; offset + kThingSize <= data.size(); offset += kThingSize) {
        things.push_back({
            .x = readInt16(data, offset),
            .y = readInt16(data, offset + 2),
            .angle = readInt16(data, offset + 4),
            .type = readInt16(data, offset + 6),
            .options = readInt16(data, offset + 8),
        });
    }

    return things;
}

std::vector<MapSeg> readSegs(std::span<const std::byte> data) {
    std::vector<MapSeg> segs;

    for (std::size_t offset = 0; offset + kSegSize <= data.size(); offset += kSegSize) {
        segs.push_back({.start = readUint16(data, offset),
                        .end = readUint16(data, offset + 2),
                        .angle = readInt16(data, offset + 4),
                        .line = readUint16(data, offset + 6),
                        .side = readInt16(data, offset + 8),
                        .offset = readInt16(data, offset + 10)});
    }

    return segs;
}

std::vector<MapSubSector> readSubSectors(std::span<const std::byte> data) {
    std::vector<MapSubSector> subSectors;

    for (std::size_t offset = 0; offset + kSubSectorSize <= data.size(); offset += kSubSectorSize) {
        subSectors.push_back({.segCount = readUint16(data, offset), .firstSeg = readUint16(data, offset + 2)});
    }

    return subSectors;
}

std::vector<MapNode> readNodes(std::span<const std::byte> data) {
    std::vector<MapNode> nodes;

    for (std::size_t offset = 0; offset + kNodeSize <= data.size(); offset += kNodeSize) {
        MapNode node{
            .x = readInt16(data, offset),
            .y = readInt16(data, offset + 2),
            .dx = readInt16(data, offset + 4),
            .dy = readInt16(data, offset + 6),
            .children = {readUint16(data, offset + 24), readUint16(data, offset + 26)},
        };

        for (std::size_t i = 0; i < 4; ++i) {
            node.boxes[0][i] = readInt16(data, offset + 8 + (i * 2));
            node.boxes[1][i] = readInt16(data, offset + 16 + (i * 2));
        }

        nodes.push_back(node);
    }

    return nodes;
}

} // namespace doom::wad
