// Ported from linuxdoom-1.10/p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/MapLoader.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/BlockMap.h"
#include "play/Map.h"
#include "render/Bsp.h"
#include "wad/MapFormat.h"
#include "wad/WadFile.h"

namespace doom::play {

namespace {

using math::Fixed;
using wad::MapLump;

// A pointer to the piece that another one names by its position. The original does not check that it exists
template <typename Piece> Piece* pieceAt(std::vector<Piece>& pieces, std::size_t index) {
    if (index >= pieces.size()) {
        throw std::runtime_error("damaged map: it uses a piece that does not exist");
    }

    return &pieces[index];
}

// A line without one of its sides has -1 in its place
Side* sideAt(std::vector<Side>& sides, std::int16_t index) {
    return index == -1 ? nullptr : pieceAt(sides, static_cast<std::uint16_t>(index));
}

Seg makeSeg(Map& map, const wad::MapSeg& stored) {
    Line* line = pieceAt(map.lines, stored.line);
    Side* side = stored.side == 0 ? line->front : line->back;
    const Side* otherSide = stored.side == 0 ? line->back : line->front;
    const bool isTwoSided = (line->flags & wad::MapLineDef::kTwoSided) != 0;

    if (side == nullptr || (isTwoSided && otherSide == nullptr)) {
        throw std::runtime_error("damaged map: a line does not have a side it needs");
    }

    return {.start = pieceAt(map.vertexes, stored.start),
            .end = pieceAt(map.vertexes, stored.end),
            .offset = Fixed::fromInt(stored.offset),
            // 16 bits in the file, the high half of an angle
            .angle = math::Angle::fromRaw(std::uint32_t{static_cast<std::uint16_t>(stored.angle)} << 16),
            .side = side,
            .line = line,
            .frontSector = side->sector,
            .backSector = isTwoSided ? otherSide->sector : nullptr};
}

SubSector makeSubSector(const Map& map, const wad::MapSubSector& stored) {
    const std::size_t first = stored.firstSeg;

    if (stored.segCount == 0 || first + stored.segCount > map.segs.size()) {
        throw std::runtime_error("damaged map: a subsector without its segs");
    }

    // All its segs face the same sector (P_GroupLines)
    return {.sector = map.segs[first].frontSector, .segs = std::span(map.segs).subspan(first, stored.segCount)};
}

// Tells each sector which lines it has (P_GroupLines)
void groupLines(Map& map) {
    for (Line& line : map.lines) {
        Sector* front = line.front != nullptr ? line.front->sector : nullptr;
        Sector* back = line.back != nullptr ? line.back->sector : nullptr;

        if (front != nullptr) {
            front->lines.push_back(&line);
        }

        if (back != nullptr && back != front) {
            back->lines.push_back(&line);
        }
    }
}

} // namespace

Map loadMap(const wad::WadFile& wad, std::string_view name) {
    const auto read = [&](MapLump lump) { return wad::findMapLump(wad, name, lump); };
    Map map;

    // The order matters: each piece points to others that have to be there already. And a vector that grows moves its
    // pieces, so nothing points to one until it is complete
    for (const auto& vertex : wad::readVertexes(read(MapLump::Vertexes))) {
        map.vertexes.push_back({.x = Fixed::fromInt(vertex.x), .y = Fixed::fromInt(vertex.y)});
    }

    for (const auto& sector : wad::readSectors(read(MapLump::Sectors))) {
        map.sectors.push_back({
            .floorHeight = Fixed::fromInt(sector.floorHeight),
            .ceilingHeight = Fixed::fromInt(sector.ceilingHeight),
            .floorPicture = sector.floorPicture,
            .ceilingPicture = sector.ceilingPicture,
            .lightLevel = sector.lightLevel,
            .special = sector.special,
            .tag = sector.tag,
            .lines = {},
            .objects = {},
        });
    }

    for (const auto& side : wad::readSideDefs(read(MapLump::SideDefs))) {
        map.sides.push_back({
            .textureOffset = Fixed::fromInt(side.textureOffset),
            .rowOffset = Fixed::fromInt(side.rowOffset),
            .topTexture = side.topTexture,
            .bottomTexture = side.bottomTexture,
            .middleTexture = side.middleTexture,
            .sector = pieceAt(map.sectors, side.sector),
        });
    }

    for (const auto& line : wad::readLineDefs(read(MapLump::LineDefs))) {
        map.lines.push_back({
            .start = pieceAt(map.vertexes, line.start),
            .end = pieceAt(map.vertexes, line.end),
            .flags = line.flags,
            .special = line.special,
            .tag = line.tag,
            .front = sideAt(map.sides, line.sides[0]),
            .back = sideAt(map.sides, line.sides[1]),
        });
    }

    groupLines(map);

    for (const auto& seg : wad::readSegs(read(MapLump::Segs))) {
        map.segs.push_back(makeSeg(map, seg));
    }

    for (const auto& subSector : wad::readSubSectors(read(MapLump::SubSectors))) {
        map.subSectors.push_back(makeSubSector(map, subSector));
    }

    map.bsp = render::Bsp(wad::readNodes(read(MapLump::Nodes)));
    map.blockMap = BlockMap(read(MapLump::BlockMap), map.lines);
    map.things = wad::readThings(read(MapLump::Things));

    return map;
}

} // namespace doom::play
