// Ported from linuxdoom-1.10/r_draw.h and r_draw.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "math/Fixed.h"
#include "render/Lights.h"
#include "render/Textures.h"
#include "video/Screen.h"

namespace doom::render {

// A column of a texture and how it is seen.
struct TexturedColumn {
    Texture::Column pixels;
    math::Fixed top;  // the height of its first row, from the camera (dc_texturemid)
    math::Fixed step; // how much it goes down in the texture for each pixel of the screen (dc_iscale)
    ColorMap colors;  // its light (dc_colormap)
};

// Draws the rows from `first` to `last`, both included, of the column x of the screen (R_DrawColumn). Nothing if
// `first` is below `last`. They have to be inside the screen.
void drawColumn(video::Screen& screen, int x, int first, int last, const TexturedColumn& column);

// The rows of a wall for each pixel at that scale: 1 / scale.
math::Fixed textureStep(math::Fixed scale);

// A column with holes and how it is seen.
struct MaskedColumn {
    std::span<const Post> posts;
    math::Fixed top;   // the height of its row 0, from the camera
    math::Fixed scale; // the pixels of the screen for each row (spryscale)
    math::Fixed step;  // the rows for each pixel of the screen
    ColorMap colors;
};

// Draws the pixels of a column that are between the rows `first` and `last`, both included, and leaves the holes as
// they were (R_DrawMaskedColumn).
void drawMaskedColumn(video::Screen& screen, int x, int first, int last, const MaskedColumn& column);

// A row of a floor or a ceiling. The positions in the flat have 16 bits of fraction, like Fixed, but without sign: they
// can overflow.
struct TexturedSpan {
    std::span<const std::uint8_t, std::size_t{64} * 64> pixels;
    std::uint32_t x = 0; // in the flat, at the first pixel (ds_xfrac)
    std::uint32_t y = 0;
    math::Fixed stepX; // from a pixel to the next one (ds_xstep)
    math::Fixed stepY;
    ColorMap colors;
};

// Draws the columns from `first` to `last`, both included, of the row y of the screen (R_DrawSpan). They have to be
// inside the screen.
void drawSpan(video::Screen& screen, int y, int first, int last, const TexturedSpan& span);

} // namespace doom::render
