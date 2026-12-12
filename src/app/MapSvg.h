#pragma once

#include <span>
#include <string>

#include "wad/MapFormat.h"

namespace doom::app {

// The map seen from above, as an SVG image: solid walls in red and the other lines in gray. Not in the original: it
// lets us see a map before there is a window.
std::string mapToSvg(std::span<const wad::MapVertex> vertexes, std::span<const wad::MapLineDef> lines);

} // namespace doom::app
