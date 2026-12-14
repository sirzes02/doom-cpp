#pragma once

#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "support/MakeMap.h"
#include "support/MakeWad.h"

namespace doom::testsupport {

// A patch where each text is a column, from top to bottom, of up to 254 pixels
inline std::string makePatch(const std::vector<std::string>& columns) {
    const int width = static_cast<int>(columns.size());
    std::string header = numbers({width, static_cast<int>(columns.front().size()), 0, 0});
    std::string posts;
    for (const std::string& column : columns) {
        header += numbers({8 + (width * 4) + static_cast<int>(posts.size()), 0});
        posts += '\0';
        posts += static_cast<char>(column.size());
        posts += '\0';
        posts += column;
        posts += '\0';
        posts += '\xff';
    }
    return header + posts;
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

// A WAD with these patches, called P0, P1..., these textures and makeColorMap. The game never draws the first one
inline std::vector<std::byte> makeTextures(const std::vector<std::string>& patches,
                                           const std::vector<std::string>& textures) {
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
    return makeWad(lumps);
}

} // namespace doom::testsupport
