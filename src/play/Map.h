// Ported from linuxdoom-1.10/r_defs.h and r_state.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "play/BlockMap.h"
#include "render/Bsp.h"
#include "wad/MapFormat.h"

namespace doom::play {

// The map while it is being played. The pieces are the same as in the WAD (wad/MapFormat.h), with their numbers in
// Fixed and pointers to other pieces instead of positions. What only movement or sound needs will come with them.

struct Vertex {
    math::Fixed x;
    math::Fixed y;
};

struct Line;

struct MapObject;

class Thinker;

// Its heights change during the game: doors are ceilings that go up.
struct Sector {
    math::Fixed floorHeight;
    math::Fixed ceilingHeight;
    std::string floorPicture;
    std::string ceilingPicture;
    int lightLevel = 0;
    int special = 0;
    int tag = 0;
    std::vector<Line*> lines;        // the ones that have it at one side or at both
    std::vector<MapObject*> objects; // the things that are in it, in the order they came (thinglist)
    Thinker* mover = nullptr;        // the door or the lift that is moving it, or null if it is still (specialdata)
};

struct Side {
    math::Fixed textureOffset;
    math::Fixed rowOffset;
    std::string topTexture;
    std::string bottomTexture;
    std::string middleTexture;
    Sector* sector = nullptr;
};

struct Line {
    // Flags that say where the textures of a wall start, so that they match the ones next to it (ML_DONTPEGTOP and
    // ML_DONTPEGBOTTOM)
    static constexpr std::uint16_t kUpperFromTop = 8;
    static constexpr std::uint16_t kLowerFromBottom = 16;
    // Flags that say who cannot cross it, although it has two sides (ML_BLOCKING and ML_BLOCKMONSTERS)
    static constexpr std::uint16_t kBlocks = 1;
    static constexpr std::uint16_t kBlocksMonsters = 2;
    // It is not a wall, but the border between two sectors (ML_TWOSIDED)
    static constexpr std::uint16_t kTwoSided = 4;

    const Vertex* start = nullptr;
    const Vertex* end = nullptr;
    std::uint16_t flags = 0;
    int special = 0;
    int tag = 0;
    Side* front = nullptr;
    Side* back = nullptr; // null if the line has a single side
};

struct Seg {
    const Vertex* start = nullptr;
    const Vertex* end = nullptr;
    math::Fixed offset;
    math::Angle angle;
    Side* side = nullptr;
    Line* line = nullptr;
    Sector* frontSector = nullptr;
    Sector* backSector = nullptr; // null if it is a solid wall
};

struct SubSector {
    Sector* sector = nullptr;
    std::span<const Seg> segs;
};

struct Map {
    std::vector<Vertex> vertexes;
    std::vector<Sector> sectors;
    std::vector<Side> sides;
    std::vector<Line> lines;
    std::vector<Seg> segs;
    std::vector<SubSector> subSectors;
    std::vector<wad::MapThing> things;
    render::Bsp bsp{{}};
    BlockMap blockMap;

    Map() = default;
    ~Map() = default;
    // The pointers of a copy would go to the pieces of the first map. Moving is fine: the pieces stay where they are
    Map(const Map&) = delete;
    Map& operator=(const Map&) = delete;
    Map(Map&&) = default;
    Map& operator=(Map&&) = default;

    // The sector where a point is.
    Sector& sectorAt(math::Fixed x, math::Fixed y) const { return *subSectors.at(bsp.subSectorAt(x, y)).sector; }
};

} // namespace doom::play
