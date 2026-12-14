#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "support/MakeMap.h"
#include "support/MakeWad.h"

namespace doom::testsupport {

// A patch where each text is a column, from top to bottom, of up to 254 pixels. Those of the color `hole`, if there is
// one, are left out
inline std::string makePatch(const std::vector<std::string>& columns, std::optional<char> hole = std::nullopt) {
    const int width = static_cast<int>(columns.size());
    std::string header = numbers({width, static_cast<int>(columns.front().size()), 0, 0});
    std::string posts;

    for (const std::string& column : columns) {
        header += numbers({8 + (width * 4) + static_cast<int>(posts.size()), 0});
        std::size_t start = 0;

        while (start < column.size()) {
            if (column[start] == hole) {
                ++start;
                continue;
            }

            const std::size_t end = hole ? std::min(column.find(*hole, start), column.size()) : column.size();
            posts += static_cast<char>(start);
            posts += static_cast<char>(end - start);
            posts += '\0';
            posts += column.substr(start, end - start);
            posts += '\0';
            start = end;
        }

        posts += '\xff';
    }

    return header + posts;
}

// A patch for a sprite: with the place of the thing in it, from its left edge and from its top
inline std::string makeSprite(const std::vector<std::string>& columns, int left, int top) {
    return makePatch(columns).replace(4, 4, numbers({left, top}));
}

// A patch in a texture: its number and where it goes
inline std::string place(int patch, int left = 0, int top = 0) {
    return numbers({left, top, patch, 0, 0});
}

// A texture as it is in TEXTURE1
inline std::string makeTexture(std::string_view title, int width, int height,
                               std::initializer_list<std::string_view> places) {
    std::string bytes = name(title) + numbers({0, 0, width, height, 0, 0, static_cast<int>(places.size())});
    for (const std::string_view patch : places) {
        bytes += patch;
    }
    return bytes;
}

// A COLORMAP where the lights change nothing, except color 255: it becomes the number of the map, to know which one is
// used
inline std::string makeColorMap() {
    std::string bytes;
    for (int map = 0; map < 34; ++map) {
        for (int color = 0; color < 255; ++color) {
            bytes += static_cast<char>(color);
        }
        bytes += static_cast<char>(map);
    }
    return bytes;
}

// The name and the pixels of a flat, row by row
struct NamedFlat {
    std::string name;
    std::string pixels;
};

// A flat of a single color
inline NamedFlat plainFlat(std::string_view title, char color) {
    return {.name = std::string(title), .pixels = std::string(std::size_t{64} * 64, color)};
}

// The name and the patch of a sprite
struct NamedSprite {
    std::string name;
    std::string patch;
};

// A WAD with these patches, called P0, P1..., these textures, makeColorMap, these flats and these sprites. The game
// never draws the first texture
inline std::vector<std::byte> makeTextures(const std::vector<std::string>& patches,
                                           const std::vector<std::string>& textures,
                                           const std::vector<NamedFlat>& flats = {},
                                           const std::vector<NamedSprite>& sprites = {}) {
    std::vector<std::string> names;
    std::string patchNames = numbers({static_cast<int>(patches.size()), 0});
    for (std::size_t i = 0; i < patches.size(); ++i) {
        names.push_back("P" + std::to_string(i));
        patchNames += name(names.back());
    }

    std::string directory = numbers({static_cast<int>(textures.size()), 0});
    std::string definitions;
    for (const std::string& texture : textures) {
        directory += numbers({static_cast<int>(4 + (textures.size() * 4) + definitions.size()), 0});
        definitions += texture;
    }
    directory += definitions;

    const std::string colorMap = makeColorMap();
    std::vector<std::pair<std::string_view, std::string_view>> lumps = {
        {"PNAMES", patchNames}, {"COLORMAP", colorMap}, {"TEXTURE1", directory}};
    for (std::size_t i = 0; i < patches.size(); ++i) {
        lumps.emplace_back(names[i], patches[i]);
    }

    lumps.emplace_back("F_START", "");
    for (const NamedFlat& flat : flats) {
        lumps.emplace_back(flat.name, flat.pixels);
    }
    lumps.emplace_back("F_END", "");

    lumps.emplace_back("S_START", "");
    for (const NamedSprite& sprite : sprites) {
        lumps.emplace_back(sprite.name, sprite.patch);
    }
    lumps.emplace_back("S_END", "");

    return makeWad(lumps);
}

} // namespace doom::testsupport
