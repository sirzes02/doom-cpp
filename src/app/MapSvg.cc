#include "app/MapSvg.h"

#include <algorithm>
#include <format>
#include <span>
#include <stdexcept>
#include <string>

#include "wad/MapFormat.h"

namespace doom::app {

namespace {

constexpr int kMargin = 64;

} // namespace

std::string mapToSvg(std::span<const wad::MapVertex> vertexes, std::span<const wad::MapLineDef> lines) {
    if (vertexes.empty()) {
        throw std::runtime_error("the map has no vertexes");
    }

    const auto [left, right] = std::ranges::minmax(vertexes, {}, &wad::MapVertex::x);
    const auto [bottom, top] = std::ranges::minmax(vertexes, {}, &wad::MapVertex::y);

    // In the map y grows upwards and in an SVG downwards, so every y changes its sign
    std::string svg = std::format("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"{} {} {} {}\" "
                                  "style=\"background:black\" stroke-width=\"8\" stroke-linecap=\"round\">\n",
                                  left.x - kMargin, -top.y - kMargin, right.x - left.x + (2 * kMargin),
                                  top.y - bottom.y + (2 * kMargin));

    for (const auto& line : lines) {
        if (line.start >= vertexes.size() || line.end >= vertexes.size()) {
            throw std::runtime_error("damaged map: a line uses a vertex that does not exist");
        }

        const auto& start = vertexes[line.start];
        const auto& end = vertexes[line.end];
        svg += std::format("<line x1=\"{}\" y1=\"{}\" x2=\"{}\" y2=\"{}\" stroke=\"{}\"/>\n", start.x, -start.y, end.x,
                           -end.y, line.isTwoSided() ? "gray" : "red");
    }

    return svg + "</svg>\n";
}

} // namespace doom::app
