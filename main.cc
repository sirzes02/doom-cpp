#include <cstddef>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "app/Arguments.h"
#include "app/MapSvg.h"
#include "app/Version.h"
#include "wad/MapFormat.h"
#include "wad/WadFile.h"

namespace {

void listLump(const doom::wad::WadFile& wad) {
    for (std::size_t i = 0; i < wad.lumps().size(); ++i) {
        const auto& lump = wad.lumps()[i];
        std::cout << std::format("{:>5}  {:<8}  {:>7} bytes\n", i, lump.name, lump.size);
    }
}

// Draws a map in build/<map>.svg, a folder git ignores: maps are id Software's
void drawMap(const doom::wad::WadFile& wad, std::string_view map) {
    using doom::wad::MapLump;
    const auto vertex = doom::wad::readVertexes(doom::wad::findMapLump(wad, map, MapLump::Vertexes));
    const auto lines = doom::wad::readLineDefs(doom::wad::findMapLump(wad, map, MapLump::LineDefs));
    const std::string path = std::format("build/{}.svg", map);
    std::ofstream file(path);

    file << doom::app::mapToSvg(vertex, lines);

    if (!file) {
        throw std::runtime_error("cannot write " + path);
    }

    std::cout << std::format("{} vertexes, {} lines: {}\n", vertex.size(), lines.size(), path);
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const doom::app::Arguments arguments(std::span(argv, static_cast<std::size_t>(argc)));
        std::cout << "DOOM v" << doom::app::versionText() << " (C++ port)\n";

        // -iwad is not in the original, which looked for doom1.wad and others by itself. Later ports added it
        const auto path = arguments.valueAfter("-iwad").value_or("wads/doom1.wad");
        const auto wad = doom::wad::WadFile::open(path);

        if (const auto map = arguments.valueAfter("-map")) {
            drawMap(wad, *map);
        } else {
            listLump(wad);
        }

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";

        return 1;
    }
}
