// Ported from linuxdoom-1.10/r_data.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "render/Flats.h"
#include "render/Lights.h"
#include "render/SpritePictures.h"
#include "render/Textures.h"
#include "wad/WadFile.h"

namespace doom::render {

// What the renderer needs from the WAD, the same for all the maps (R_InitData).
struct Graphics {
    explicit Graphics(const wad::WadFile& wad) : textures(wad), flats(wad), sprites(wad), lights(wad) {}

    // Moves the pictures that are animated to a tic.
    void update(int tic) {
        textures.update(tic);
        flats.update(tic);
    }

    Textures textures;
    Flats flats;
    SpritePictures sprites;
    Lights lights;
};

} // namespace doom::render
