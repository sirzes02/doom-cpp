// Ported from linuxdoom-1.10/w_wad.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "wad/WadFile.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "wad/ByteOrder.h"

namespace doom::wad {

namespace {

// wadinfo_t: 4 letters, the number of lumps and the position of the directory
constexpr std::size_t kHeaderSize = 12;
// filelump_t: position, size and name
constexpr std::size_t kEntrySize = 16;
constexpr std::size_t kNameSize = 8;

// Text of up to `size` characters: a shorter one is filled with zeros
std::string readText(std::span<const std::byte> data, std::size_t offset, std::size_t size) {
    std::string text;

    for (const std::byte letter : data.subspan(offset, size)) {
        if (letter == std::byte{0}) {
            break;
        }

        text.push_back(std::to_integer<char>(letter));
    }

    return text;
}

// True if `size` bytes from `position` are inside a file of `fileSize` bytes. 64 bits, so the sum cannot overflow
bool isInside(std::int64_t position, std::int64_t size, std::size_t fileSize) {
    return position >= 0 && size >= 0 && position + size <= static_cast<std::int64_t>(fileSize);
}

} // namespace

WadFile WadFile::open(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        throw std::runtime_error("cannot open " + path.string());
    }

    std::vector<char> characters(std::filesystem::file_size(path));

    if (!file.read(characters.data(), static_cast<std::streamsize>(characters.size()))) {
        throw std::runtime_error("cannot read " + path.string());
    }

    std::vector<std::byte> bytes(characters.size());
    std::ranges::transform(characters, bytes.begin(), [](char c) { return static_cast<std::byte>(c); });

    return WadFile(std::move(bytes));
}

WadFile::WadFile(std::vector<std::byte> bytes) : bytes_(std::move(bytes)) {
    if (bytes_.size() < kHeaderSize) {
        throw std::runtime_error("not a WAD: too short");
    }

    const std::string identification = readText(bytes_, 0, 4);

    if (identification != "IWAD" && identification != "PWAD") {
        throw std::runtime_error("not a WAD: it does not start with IWAD or PWAD");
    }

    const std::int64_t count = readInt32(bytes_, 4);
    const std::int64_t directory = readInt32(bytes_, 8);

    if (!isInside(directory, count * static_cast<std::int64_t>(kEntrySize), bytes_.size())) {
        throw std::runtime_error("damaged WAD: the directory is outside the file");
    }

    const auto lumpCount = static_cast<std::size_t>(count);

    for (std::size_t i = 0; i < lumpCount; ++i) {
        const std::size_t entry = static_cast<std::size_t>(directory) + (i * kEntrySize);
        const std::int32_t position = readInt32(bytes_, entry);
        const std::int32_t size = readInt32(bytes_, entry + 4);
        const std::string name = readText(bytes_, entry + 8, kNameSize);

        if (!isInside(position, size, bytes_.size())) {
            throw std::runtime_error("damaged WAD: lump " + name + " is outside the file");
        }

        lumps_.push_back(
            {.name = name, .position = static_cast<std::size_t>(position), .size = static_cast<std::size_t>(size)});
    }
}

std::optional<std::size_t> WadFile::find(std::string_view name) const {
    // Names are stored in upper case, and only 8 characters count
    std::string wanted{name.substr(0, kNameSize)};
    std::ranges::transform(wanted, wanted.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    // Backwards: when a name is repeated, the last one wins
    for (std::size_t i = lumps_.size(); i > 0; --i) {
        if (lumps_[i - 1].name == wanted) {
            return i - 1;
        }
    }

    return std::nullopt;
}

std::span<const std::byte> WadFile::data(const Lump& lump) const {
    return std::span(bytes_).subspan(lump.position, lump.size);
}

} // namespace doom::wad
