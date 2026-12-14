#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace doom::wad {

// The names of lumps, textures and flats are the same in upper and lower case: they are compared in upper case.
inline std::string toUpper(std::string_view text) {
    std::string upper(text);
    std::ranges::transform(upper, upper.begin(),
                           [](unsigned char letter) { return static_cast<char>(std::toupper(letter)); });

    return upper;
}

} // namespace doom::wad
