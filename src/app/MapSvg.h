#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "wad/MapFormat.h"

namespace doom::app {

// A piece of the map filled with one color, from red for the nearest one (0) to blue for the farthest one (255).
struct MapArea {
    std::vector<wad::MapVertex> corners;
    int distance = 0;
};

// The subsectors, colored by their place in `order`.
std::vector<MapArea> colorSubSectors(std::span<const wad::MapVertex> vertexes, std::span<const wad::MapSeg> segs,
                                     std::span<const wad::MapSubSector> subSectors, std::span<const std::size_t> order);

// The map seen from above, as an SVG image: solid walls in white and the other lines in gray, over the areas. Not in
// the original: it lets us see a map before there is a renderer.
std::string mapToSvg(std::span<const wad::MapVertex> vertexes, std::span<const wad::MapLineDef> lines,
                     std::span<const MapArea> areas = {});

} // namespace doom::app
