#include <algorithm>
#include <chrono>
#include <cstddef>
#include <exception>
#include <format>
#include <fstream>
#include <ios>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "app/Arguments.h"
#include "app/Event.h"
#include "app/FreeWalk.h"
#include "app/Keyboard.h"
#include "app/MapSvg.h"
#include "app/ScreenPpm.h"
#include "app/TicCounter.h"
#include "app/Version.h"
#include "math/Angle.h"
#include "math/Fixed.h"
#include "platform/Window.h"
#include "play/Map.h"
#include "play/MapLoader.h"
#include "render/Textures.h"
#include "render/View.h"
#include "render/Walls.h"
#include "video/Palette.h"
#include "video/Screen.h"
#include "wad/MapFormat.h"
#include "wad/WadFile.h"

namespace {

void listLump(const doom::wad::WadFile& wad) {
    for (std::size_t i = 0; i < wad.lumps().size(); ++i) {
        const auto& lump = wad.lumps()[i];
        std::cout << std::format("{:>5}  {:<8}  {:>7} bytes\n", i, lump.name, lump.size);
    }
}

// Writes in build/, a folder git ignores: what comes out of a WAD is id Software's
void writeFile(const std::string& name, std::string_view contents) {
    const std::string path = "build/" + name;
    std::ofstream file(path, std::ios::binary);
    file << contents;
    if (!file) {
        throw std::runtime_error("cannot write " + path);
    }
    std::cout << path << "\n";
}

// Where the first player starts
const doom::wad::MapThing& findStart(const doom::play::Map& map) {
    using doom::wad::MapThing;

    const auto start = std::ranges::find(map.things, MapThing::kPlayer1Start, &MapThing::type);

    if (start == map.things.end()) {
        throw std::runtime_error("the map has no place for the player");
    }

    return *start;
}

// Draws a map with its subsectors colored from the nearest to the farthest, seen from where the player starts
void drawMap(const doom::wad::WadFile& wad, std::string_view name) {
    using doom::math::Fixed;
    using doom::wad::MapLump;

    const auto map = doom::play::loadMap(wad, name);
    const auto& player = findStart(map);
    const Fixed x = Fixed::fromInt(player.x);
    const Fixed y = Fixed::fromInt(player.y);
    const auto& sector = map.sectorAt(x, y);
    std::cout << std::format("{} sectors. The player starts at ({}, {}): floor {} at {}, ceiling {} at {}, light {}\n",
                             map.sectors.size(), player.x, player.y, sector.floorPicture, sector.floorHeight.toInt(),
                             sector.ceilingPicture, sector.ceilingHeight.toInt(), sector.lightLevel);

    const auto read = [&](MapLump lump) { return doom::wad::findMapLump(wad, name, lump); };
    const auto vertexes = doom::wad::readVertexes(read(MapLump::Vertexes));
    const auto lines = doom::wad::readLineDefs(read(MapLump::LineDefs));
    const auto segs = doom::wad::readSegs(read(MapLump::Segs));
    const auto subSectors = doom::wad::readSubSectors(read(MapLump::SubSectors));
    const auto areas = doom::app::colorSubSectors(vertexes, segs, subSectors, map.bsp.nearToFar(x, y));
    writeFile(std::format("{}.svg", name), doom::app::mapToSvg(vertexes, lines, areas));
}

std::span<const std::byte> findLump(const doom::wad::WadFile& wad, std::string_view name) {
    const auto index = wad.find(name);
    if (!index) {
        throw std::runtime_error("lump not found: " + std::string(name));
    }
    return wad.data(wad.lumps()[*index]);
}

// A screen with a picture of the WAD in the middle
doom::video::Screen drawPatch(const doom::wad::WadFile& wad, std::string_view name) {
    using doom::video::Screen;
    const auto patch = findLump(wad, name);
    const auto header = doom::video::readPatchHeader(patch);

    Screen screen;
    screen.drawPatch(((Screen::kWidth - header.width) / 2) + header.left,
                     ((Screen::kHeight - header.height) / 2) + header.top, patch);

    return screen;
}

// What is seen from a place of the map, with the eyes at the height of the player's (VIEWHEIGHT)
doom::video::Screen drawView(const doom::play::Map& map, const doom::render::Textures& textures,
                             doom::render::View& view, const doom::app::FreeWalk& walk) {
    constexpr auto kEyes = doom::math::Fixed::fromInt(41);
    const auto floor = map.sectorAt(walk.x(), walk.y()).floorHeight;
    view.setCamera({.x = walk.x(), .y = walk.y(), .z = floor + kEyes, .angle = walk.angle()});
    doom::video::Screen screen;
    doom::render::Walls(view, textures, screen).draw(map);

    return screen;
}

doom::app::FreeWalk walkFromStart(const doom::play::Map& map) {
    using doom::math::Fixed;

    const auto& start = findStart(map);
    // Things only look in 8 directions
    const auto angle = doom::math::Angle::fromRaw(doom::math::kAngle45.raw() * static_cast<unsigned>(start.angle / 45));

    return {Fixed::fromInt(start.x), Fixed::fromInt(start.y), angle};
}

// The title screen and, after Enter, a walk through the first map. Until Escape or the window is closed
void run(const doom::wad::WadFile& wad, const doom::video::Palette& palette) {
    using doom::app::EventType;
    const auto title = drawPatch(wad, "TITLEPIC");
    const auto map = doom::play::loadMap(wad, "E1M1");
    const doom::render::Textures textures(wad);

    doom::platform::Window window("DOOM");
    window.setPalette(palette);

    doom::app::Keyboard keyboard;
    doom::app::FreeWalk walk = walkFromStart(map);
    doom::render::View view;
    doom::app::TicCounter tics;
    const auto start = std::chrono::steady_clock::now();
    bool onTitle = true;

    while (true) {
        for (const auto& event : window.takeEvents()) {
            if (event.type == EventType::Quit ||
                (event.type == EventType::KeyDown && event.key == doom::app::kKeyEscape)) {
                return;
            }

            if (event.type == EventType::KeyDown && event.key == doom::app::kKeyEnter) {
                onTitle = false;
            }

            keyboard.handle(event);
        }

        const auto time = std::chrono::steady_clock::now() - start;

        for (int left = tics.advanceTo(std::chrono::duration_cast<std::chrono::microseconds>(time)); left > 0; --left) {
            if (!onTitle) {
                walk.update(keyboard);
            }
        }

        window.show(onTitle ? title : drawView(map, textures, view, walk));
    }
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const doom::app::Arguments arguments(std::span(argv, static_cast<std::size_t>(argc)));
        std::cout << "DOOM v" << doom::app::versionText() << " (C++ port)\n";

        // -iwad is not in the original, which looked for doom1.wad and others by itself. Later ports added it
        const auto path = arguments.valueAfter("-iwad").value_or("wads/doom1.wad");
        const auto wad = doom::wad::WadFile::open(path);
        if (arguments.has("-lumps")) {
            listLump(wad);
        } else if (const auto map = arguments.valueAfter("-map")) {
            drawMap(wad, *map);
        } else {
            const auto paletteIndex = std::stoul(std::string(arguments.valueAfter("-palette").value_or("0")));
            const auto palette = doom::video::readPalette(findLump(wad, "PLAYPAL"), paletteIndex);

            if (const auto patch = arguments.valueAfter("-patch")) {
                writeFile(std::format("{}.ppm", *patch), doom::app::screenToPpm(drawPatch(wad, *patch), palette));
            } else {
                run(wad, palette);
            }
        }

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";

        return 1;
    }
}
