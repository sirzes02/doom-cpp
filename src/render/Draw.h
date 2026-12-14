// Ported from linuxdoom-1.10/r_draw.h and r_draw.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "math/Fixed.h"
#include "render/Lights.h"
#include "render/Textures.h"
#include "video/Screen.h"

namespace doom::render {

// A column of a texture and how it is seen.
struct TexturedColumn {
    Texture::Column pixels;
    math::Fixed top;   // the height of its first row, from the camera (dc_texturemid)
    math::Fixed scale; // the pixels of the screen that each one of the texture takes. More than 0
    ColorMap colors;   // its light (dc_colormap)
};

// Draws the rows from `first` to `last`, both included, of the column x of the screen (R_DrawColumn). Nothing if
// `first` is below `last`. They have to be inside the screen.
void drawColumn(video::Screen& screen, int x, int first, int last, const TexturedColumn& column);

} // namespace doom::render
