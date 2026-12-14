// Ported from linuxdoom-1.10/r_things.h and r_things.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <vector>

#include "math/Fixed.h"
#include "play/MapObject.h"
#include "render/ColumnClipper.h"
#include "render/Graphics.h"
#include "render/Lights.h"
#include "render/SpritePictures.h"
#include "render/View.h"
#include "render/WallPieces.h"
#include "video/Screen.h"

namespace doom::render {

// The things of a picture. They are flat and always face the camera.
class Sprites {
public:
    Sprites(const View& view, const Graphics& graphics, video::Screen& screen)
        : view_(&view), graphics_(&graphics), screen_(&screen) {}

    void clear() { sprites_.clear(); }

    // Nothing if it is out of view (R_ProjectSprite). The original only has room for 128.
    void add(const play::MapObject& object);

    // From far to near, each one without what the walls hide of it. The gratings behind one are drawn before it
    // (R_DrawMasked).
    void draw(WallPieces& walls);

private:
    // A thing on the screen (vissprite_t)
    struct Sprite {
        const SpritePicture* picture = nullptr;
        // Its place in the map
        math::Fixed x;
        math::Fixed y;
        math::Fixed bottom;
        math::Fixed top;
        // And on the screen
        ColumnRange columns;
        math::Fixed scale;
        math::Fixed firstColumn; // the column of the picture at the first one of the screen (startfrac)
        math::Fixed step;        // how much it advances in the picture for each column. Negative if it is flipped
        ColorMap colors;
    };

    void drawSprite(const Sprite& sprite, WallPieces& walls);

    const View* view_;
    const Graphics* graphics_;
    video::Screen* screen_;
    std::vector<Sprite> sprites_;
};

} // namespace doom::render
