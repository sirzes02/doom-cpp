#include "app/MapSvg.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "wad/MapFormat.h"

namespace doom::app {

namespace {

constexpr int kMargin = 64;

const wad::MapVertex& vertexAt(std::span<const wad::MapVertex> vertexes, std::size_t index) {
    if (index >= vertexes.size()) {
        throw std::runtime_error("damaged map: a line uses a vertex that does not exist");
    }

    return vertexes[index];
}

} // namespace

std::vector<MapArea> colorSubSectors(std::span<const wad::MapVertex> vertexes, std::span<const wad::MapSeg> segs,
                                     std::span<const wad::MapSubSector> subSectors,
                                     std::span<const std::size_t> order) {
    std::vector<MapArea> areas;

    for (std::size_t i = 0; i < order.size(); ++i) {
        const auto& subSector = subSectors[order[i]];
        MapArea area;
        area.distance = static_cast<int>(i * 255 / order.size());

        for (const auto& seg : segs.subspan(subSector.firstSeg, subSector.segCount)) {
            area.corners.push_back(vertexAt(vertexes, seg.start));
            area.corners.push_back(vertexAt(vertexes, seg.end));
        }

        areas.push_back(area);
    }

    return areas;
}

std::string mapToSvg(std::span<const wad::MapVertex> vertexes, std::span<const wad::MapLineDef> lines,
                     std::span<const MapArea> areas) {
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

    for (const auto& area : areas) {
        svg += "<polygon points=\"";

        for (const auto& corner : area.corners) {
            svg += std::format("{},{} ", corner.x, -corner.y);
        }

        svg += std::format("\" fill=\"rgb({},60,{})\"/>\n", 255 - area.distance, area.distance);
    }

    for (const auto& line : lines) {
        const auto& start = vertexAt(vertexes, line.start);
        const auto& end = vertexAt(vertexes, line.end);
        svg += std::format("<line x1=\"{}\" y1=\"{}\" x2=\"{}\" y2=\"{}\" stroke=\"{}\"/>\n", start.x, -start.y, end.x,
                           -end.y, line.isTwoSided() ? "gray" : "white");
    }

    return svg + "</svg>\n";
}

} // namespace doom::app
