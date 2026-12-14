// Ported from linuxdoom-1.10/r_data.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Textures.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "math/Fixed.h"
#include "render/Animations.h"
#include "render/Posts.h"
#include "video/Screen.h"
#include "wad/ByteOrder.h"
#include "wad/Names.h"
#include "wad/WadFile.h"

namespace doom::render {

namespace {

using Bytes = std::span<const std::byte>;

// The textures of the two versions of Doom that change (animdefs)
constexpr std::array kAnimations = {
    AnimationNames{.first = "BLODGR1", .last = "BLODGR4"},   AnimationNames{.first = "SLADRIP1", .last = "SLADRIP3"},
    AnimationNames{.first = "BLODRIP1", .last = "BLODRIP4"}, AnimationNames{.first = "FIREWALA", .last = "FIREWALL"},
    AnimationNames{.first = "GSTFONT1", .last = "GSTFONT3"}, AnimationNames{.first = "FIRELAV3", .last = "FIRELAVA"},
    AnimationNames{.first = "FIREMAG1", .last = "FIREMAG3"}, AnimationNames{.first = "FIREBLU1", .last = "FIREBLU2"},
    AnimationNames{.first = "ROCKRED1", .last = "ROCKRED3"}, AnimationNames{.first = "BFALL1", .last = "BFALL4"},
    AnimationNames{.first = "SFALL1", .last = "SFALL4"},     AnimationNames{.first = "WFALL1", .last = "WFALL4"},
    AnimationNames{.first = "DBRAIN1", .last = "DBRAIN4"},
};

constexpr std::size_t kNameSize = 8;
constexpr std::size_t kTextureHeaderSize = 22; // maptexture_t
constexpr std::size_t kPieceSize = 10;         // mappatch_t
constexpr std::size_t kPatchHeaderSize = 8;    // patch_t
constexpr std::size_t kPostHeaderSize = 3;     // post_t and an unused byte

// A patch and its place in a texture (texpatch_t)
struct Piece {
    int left = 0;
    int top = 0;
    int width = 0;
    Bytes patch;
};

// What there is in `data` from `offset`, up to `size` bytes
Bytes slice(Bytes data, std::size_t offset, std::size_t size) {
    if (offset > data.size()) {
        throw std::out_of_range("damaged patch");
    }

    return data.subspan(offset, std::min(size, data.size() - offset));
}

// Where the posts of a column of the patch start
std::size_t columnOffset(Bytes patch, int column) {
    return static_cast<std::size_t>(wad::readInt32(patch, kPatchHeaderSize + (static_cast<std::size_t>(column) * 4)));
}

void copyBytes(Bytes from, std::span<std::uint8_t> to) {
    std::ranges::transform(from, to.begin(), [](std::byte value) { return std::to_integer<std::uint8_t>(value); });
}

// Puts a column of a patch over what there is in `column`, cutting what is out of it (R_DrawColumnInCache)
void pasteColumn(Bytes patch, std::size_t offset, int top, std::span<std::uint8_t> column) {
    for (const Post& post : readPosts(patch, offset)) {
        const int first = top + post.top;
        const int last = std::min(first + static_cast<int>(post.pixels.size()), static_cast<int>(column.size()));
        const int start = std::max(first, 0);

        // A post that starts above the texture should lose its first pixels. The original loses the last ones, and so
        // do we
        if (start < last) {
            std::ranges::copy(std::span(post.pixels).first(static_cast<std::size_t>(last - start)),
                              column.subspan(static_cast<std::size_t>(start)).begin());
        }
    }
}

// Calls `action` with each piece and each column of the texture it has
template <typename Action> void forEachColumn(std::span<const Piece> pieces, int width, Action action) {
    for (const Piece& piece : pieces) {
        for (int x = std::max(piece.left, 0); x < std::min(piece.left + piece.width, width); ++x) {
            action(piece, static_cast<std::size_t>(x), columnOffset(piece.patch, x - piece.left));
        }
    }
}

// How many patches there are in each column of the texture
std::vector<int> countPatches(std::span<const Piece> pieces, int width) {
    std::vector<int> counts(static_cast<std::size_t>(width));
    forEachColumn(pieces, width, [&](const Piece&, std::size_t x, std::size_t) { ++counts[x]; });
    return counts;
}

// The posts of each column of the texture. In the columns with several patches, the original reads as posts what is
// not: the pixels of the composed column. They are seen as stripes of any color (the "Medusa effect"), and some crash
// the game. No map of the original has them, so here they are just drawn well, one patch over another
std::vector<std::vector<Post>> collectPosts(int width, std::span<const Piece> pieces) {
    const std::vector<int> patchColumns = countPatches(pieces, width);
    std::vector<std::vector<Post>> columns(static_cast<std::size_t>(width));

    forEachColumn(pieces, width, [&](const Piece& piece, std::size_t x, std::size_t offset) {
        for (Post& post : readPosts(piece.patch, offset)) {
            // As in `compose`, a single patch does not move
            post.top += patchColumns[x] > 1 ? piece.top : 0;
            columns[x].push_back(std::move(post));
        }
    });

    return columns;
}

// R_GenerateLookup and R_GenerateComposite. The columns with a single patch are not composed: the original draws them
// from the patch itself, as they are, even if the texture puts it higher or lower. The others go one after another in
// a block.
std::vector<std::uint8_t> compose(int width, int height, std::span<const Piece> pieces) {
    const auto columns = static_cast<std::size_t>(width);
    const auto rows = static_cast<std::size_t>(height);
    const std::vector<int> patchColumns = countPatches(pieces, width);

    std::vector<std::size_t> blockOffsets(columns);
    std::size_t blockSize = 0;

    for (std::size_t x = 0; x < columns; ++x) {
        blockOffsets[x] = blockSize;
        blockSize += patchColumns[x] > 1 ? rows : 0;
    }

    // With zeros at the end, so that the last column can also be read whole
    std::vector<std::uint8_t> block(blockSize + Texture::kRows);
    std::vector<std::uint8_t> pixels(columns * Texture::kRows);

    forEachColumn(pieces, width, [&](const Piece& piece, std::size_t x, std::size_t offset) {
        if (patchColumns[x] > 1) {
            pasteColumn(piece.patch, offset, piece.top, std::span(block).subspan(blockOffsets[x], rows));
        } else {
            copyBytes(slice(piece.patch, offset + kPostHeaderSize, Texture::kRows),
                      std::span(pixels).subspan(x * Texture::kRows, Texture::kRows));
        }
    });

    for (std::size_t x = 0; x < columns; ++x) {
        if (patchColumns[x] > 1) {
            std::ranges::copy(std::span(block).subspan(blockOffsets[x], Texture::kRows),
                              std::span(pixels).subspan(x * Texture::kRows).begin());
        }
    }

    return pixels;
}

// The patches a texture can use: their names are in PNAMES, and textures refer to them by number
std::vector<std::string> readPatchName(Bytes data) {
    std::vector<std::string> names;
    const int count = wad::readInt32(data, 0);

    for (int i = 0; i < count; ++i) {
        const std::size_t offset = 4 + (static_cast<std::size_t>(i) * kNameSize);
        names.push_back(wad::readText(data.subspan(0, std::min(data.size(), offset + kNameSize)), offset, kNameSize));
    }

    return names;
}

} // namespace

Texture::Texture(int width, int height, std::vector<std::uint8_t> pixels, std::vector<std::vector<Post>> posts)
    // The largest power of two that fits in the width, less one: a fast way to get the remainder
    : widthMask_(static_cast<int>(std::bit_floor(static_cast<unsigned>(width))) - 1),
      height_(math::Fixed::fromInt(height)), pixels_(std::move(pixels)), posts_(std::move(posts)) {}

Texture::Column Texture::column(int x) const {
    return std::span(pixels_).subspan(wrap(x) * kRows).first<kRows>();
}

std::span<const Post> Texture::posts(int x) const {
    return posts_[wrap(x)];
}

Textures::Textures(const wad::WadFile& wad) {
    addLump(wad, "TEXTURE1");

    // Only in the full game
    if (wad.find("TEXTURE2")) {
        addLump(wad, "TEXTURE2");
    }

    animations_ = Animations(numbers_, kAnimations);
}

void Textures::addLump(const wad::WadFile& wad, std::string_view lump) {
    const std::vector<std::string> patchNames = readPatchName(wad.data("PNAMES"));
    const Bytes data = wad.data(lump);
    const int count = wad::readInt32(data, 0);

    for (int i = 0; i < count; ++i) {
        const auto entry = static_cast<std::size_t>(wad::readInt32(data, 4 + (static_cast<std::size_t>(i) * 4)));
        const int width = wad::readInt16(data, entry + 12);
        const int height = wad::readInt16(data, entry + 14);
        const int pieceCount = wad::readInt16(data, entry + 20);

        if (width <= 0 || height <= 0) {
            throw std::out_of_range("damaged texture");
        }

        std::vector<Piece> pieces;

        for (int j = 0; j < pieceCount; ++j) {
            const std::size_t offset = entry + kTextureHeaderSize + (static_cast<std::size_t>(j) * kPieceSize);
            const auto patchNumber = static_cast<std::size_t>(wad::readInt16(data, offset + 4));
            const Bytes patch = wad.data(patchNames.at(patchNumber));
            pieces.push_back({.left = wad::readInt16(data, offset),
                              .top = wad::readInt16(data, offset + 2),
                              .width = video::readPatchHeader(patch).width,
                              .patch = patch});
        }

        // If a name is repeated, the first one counts
        numbers_.try_emplace(wad::toUpper(wad::readText(data, entry, kNameSize)), textures_.size());
        textures_.emplace_back(width, height, compose(width, height, pieces), collectPosts(width, pieces));
    }
}

const Texture* Textures::find(std::string_view name) const {
    if (name.starts_with('-')) {
        return nullptr;
    }

    const auto found = numbers_.find(wad::toUpper(name));

    if (found == numbers_.end()) {
        throw std::runtime_error("texture not found: " + std::string(name));
    }

    // The original uses the number 0 for no texture, so the first one of the WAD is never drawn
    return found->second == 0 ? nullptr : &textures_[animations_.current(found->second)];
}

} // namespace doom::render
