#pragma once

#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

namespace doom::testsupport {

inline void appendText(std::vector<std::byte>& bytes, std::string_view text) {
    for (const char letter : text) {
        bytes.push_back(static_cast<std::byte>(letter));
    }
}

inline void appendInt32(std::vector<std::byte>& bytes, std::size_t value) {
    for (int shift = 0; shift < 32; shift += 8) {
        bytes.push_back(static_cast<std::byte>(value >> shift));
    }
}

// A WAD in memory: the header, the contents of the lumps and the directory
inline std::vector<std::byte> makeWad(const std::vector<std::pair<std::string_view, std::string_view>>& lumps) {
    std::size_t directory = 12;
    for (const auto& [name, contents] : lumps) {
        directory += contents.size();
    }

    std::vector<std::byte> bytes;
    appendText(bytes, "PWAD");
    appendInt32(bytes, lumps.size());
    appendInt32(bytes, directory);
    for (const auto& [name, contents] : lumps) {
        appendText(bytes, contents);
    }
    std::size_t position = 12;
    for (const auto& [name, contents] : lumps) {
        appendInt32(bytes, position);
        appendInt32(bytes, contents.size());
        appendText(bytes, name);
        bytes.resize(bytes.size() + 8 - name.size());
        position += contents.size();
    }
    return bytes;
}

} // namespace doom::testsupport
