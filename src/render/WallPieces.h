// Ported from linuxdoom-1.10/r_defs.h (drawseg_t) and r_segs.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "math/Fixed.h"
#include "play/Map.h"
#include "render/ColumnClipper.h"
#include "render/Graphics.h"
#include "render/Planes.h"
#include "render/Textures.h"
#include "video/Screen.h"

namespace doom::render {

// What has to be remembered of a wall that was drawn, to know later which part of the things it hides. If it has a
// texture with holes, such as a grating, also what is needed to draw it: that can only be done after what is behind.
struct WallPiece {
    static constexpr math::Fixed kLowest = math::Fixed::fromRaw(std::numeric_limits<std::int32_t>::min());
    static constexpr math::Fixed kHighest = math::Fixed::fromRaw(std::numeric_limits<std::int32_t>::max());

    const play::Seg* seg = nullptr;
    ColumnRange range;
    math::Fixed scale; // at the first column
    math::Fixed lastScale;
    math::Fixed step; // what the scale grows in each column

    // It hides the low part of the things that start below the first height, and the high part of those that end over
    // the second one (silhouette, bsilheight and tsilheight)
    math::Fixed hidesBelow = kLowest;
    math::Fixed hidesOver = kHighest;
    // The rows that it leaves free in each column (sprtopclip and sprbottomclip)
    std::vector<RowRange> open;

    const Texture* texture = nullptr; // the one with holes, or null
    math::Fixed textureTop;           // the height of its first row, from the camera
    int light = 0;
    // Which column of the texture goes in each one (maskedtexturecol). Nothing once it is drawn
    std::vector<std::optional<int>> textureColumns;
};

// The pieces of wall of a picture, from near to far.
class WallPieces {
public:
    WallPieces(const Graphics& graphics, video::Screen& screen) : graphics_(&graphics), screen_(&screen) {}

    void clear() { pieces_.clear(); }
    void add(WallPiece piece) { pieces_.push_back(std::move(piece)); }
    std::span<WallPiece> all() { return pieces_; }

    // Draws the texture with holes of a piece, in some of its columns (R_RenderMaskedSegRange).
    void drawTexture(WallPiece& piece, ColumnRange columns);

    // Draws the textures with holes that are left, from far to near: each one over the ones behind (R_DrawMasked).
    void drawTextures();

private:
    const Graphics* graphics_;
    video::Screen* screen_;
    std::vector<WallPiece> pieces_;
};

} // namespace doom::render
