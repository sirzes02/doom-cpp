// Ported from linuxdoom-1.10/w_wad.h and w_wad.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace doom::wad {

// One entry of a WAD's directory (lumpinfo_t): a name of up to 8 characters and where its data is.
struct Lump {
    std::string name;
    std::size_t position = 0;
    std::size_t size = 0;
};

// A WAD file, whole in memory. The original read each lump from disk when it was needed and freed it when memory ran
// out (z_zone.c); the largest WADs of the time are small today.
class WadFile {
public:
    // Both throw std::runtime_error if the WAD cannot be read or is damaged.
    static WadFile open(const std::filesystem::path& path);
    explicit WadFile(std::vector<std::byte> bytes);

    const std::vector<Lump>& lumps() const { return lumps_; }

    // The index of the last lump with that name, in upper or lower case (W_CheckNumForName).
    std::optional<std::size_t> find(std::string_view name) const;

    // The contents of a lump (W_CacheLumpNum). They are valid as long as this WadFile exists.
    std::span<const std::byte> data(const Lump& lump) const;
    // The same for the last lump with that name (W_CacheLumpName). Throws std::runtime_error if there is none.
    std::span<const std::byte> data(std::string_view name) const;

private:
    std::vector<std::byte> bytes_;
    std::vector<Lump> lumps_;
};

} // namespace doom::wad
