// Ported from linuxdoom-1.10/r_data.c and r_things.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/SpritePictures.h"

#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "math/Fixed.h"
#include "video/Screen.h"
#include "wad/ByteOrder.h"
#include "wad/WadFile.h"

namespace doom::render {

namespace {

constexpr std::size_t kSpriteSize = 4; // the letters of the name that say which sprite it is
constexpr std::size_t kSideSize = 2;   // the letter of the frame and the number of the rotation

SpritePicture readPicture(std::span<const std::byte> patch) {
    constexpr std::size_t kHeaderSize = 8;
    const auto header = video::readPatchHeader(patch);
    SpritePicture picture{.width = math::Fixed::fromInt(header.width),
                          .left = math::Fixed::fromInt(header.left),
                          .top = math::Fixed::fromInt(header.top),
                          .columns = {}};

    for (int x = 0; x < header.width; ++x) {
        const int offset = wad::readInt32(patch, kHeaderSize + (static_cast<std::size_t>(x) * 4));
        picture.columns.push_back(readPosts(patch, static_cast<std::size_t>(offset)));
    }

    return picture;
}

} // namespace

SpritePictures::SpritePictures(const wad::WadFile& wad) {
    const auto start = wad.find("S_START");
    const auto end = wad.find("S_END");

    if (!start || !end) {
        throw std::runtime_error("the WAD has no sprites");
    }

    for (std::size_t i = *start + 1; i < *end; ++i) {
        const wad::Lump& lump = wad.lumps()[i];
        const std::string_view name = lump.name;

        if (name.size() != kSpriteSize + kSideSize && name.size() != kSpriteSize + (kSideSize * 2)) {
            throw std::runtime_error("wrong sprite name: " + lump.name);
        }

        const std::string_view sprite = name.substr(0, kSpriteSize);
        addSide(sprite, name.substr(kSpriteSize, kSideSize), {.picture = pictures_.size(), .isFlipped = false});

        // TROOA2A8 is the rotation 2 and, flipped, also the 8
        if (name.size() > kSpriteSize + kSideSize) {
            addSide(sprite, name.substr(kSpriteSize + kSideSize), {.picture = pictures_.size(), .isFlipped = true});
        }

        pictures_.push_back(readPicture(wad.data(lump)));
    }
}

// R_InstallSpriteLump. The original also checks here that no rotation is missing. Here, `find` does it
void SpritePictures::addSide(std::string_view sprite, std::string_view frameAndRotation, Side side) {
    const char rotation = frameAndRotation[1];

    if (rotation < '0' || rotation > '8') {
        throw std::runtime_error("wrong sprite rotation: " + std::string(sprite) + std::string(frameAndRotation));
    }

    Sides& sides = frames_[std::string(sprite) + frameAndRotation[0]];

    if (rotation == '0') {
        sides.fill(side); // the same from everywhere
    } else {
        sides.at(static_cast<std::size_t>(rotation - '1')) = side;
    }
}

SpriteSide SpritePictures::find(std::string_view sprite, int frame, int rotation) const {
    const std::string name = std::string(sprite) + static_cast<char>('A' + frame);
    const auto found = frames_.find(name);

    if (found != frames_.end()) {
        if (const auto& side = found->second.at(static_cast<std::size_t>(rotation))) {
            return {.picture = &pictures_[side->picture], .isFlipped = side->isFlipped};
        }
    }

    throw std::runtime_error("sprite not found: " + name);
}

} // namespace doom::render
