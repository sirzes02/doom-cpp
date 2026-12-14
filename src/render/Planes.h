// Ported from linuxdoom-1.10/r_plane.h, r_plane.c and r_sky.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include "math/Fixed.h"
#include "render/ColumnClipper.h"
#include "render/Flats.h"
#include "render/Graphics.h"
#include "render/View.h"
#include "video/Screen.h"

namespace doom::render {

// The picture of the ceilings where the sky is seen.
inline constexpr std::string_view kSkyFlat = "F_SKY1";

// The rows of a column where something can be drawn, both ends included. There are none if `first` is below `last`.
struct RowRange {
    int first = 0;
    int last = View::kHeight - 1;
};

// The floors and ceilings of a picture. The walls say which pixels they leave for them, and they are drawn at the end.
// They are kept in planes (visplane_t): all the pixels with the same height, picture and light.
class Planes {
public:
    Planes(const View& view, const Graphics& graphics, video::Screen& screen)
        : view_(&view), graphics_(&graphics), screen_(&screen) {}

    void clear() { planes_.clear(); }

    // The number of the plane for a floor or ceiling, new or not (R_FindPlane). `picture` has to last until `draw`.
    std::size_t find(math::Fixed height, std::string_view picture, int lightLevel);

    // A plane only has one range of rows in each column. This gives the same plane if it has nothing yet in these
    // columns, or a new one that is equal (R_CheckPlane).
    std::size_t reserve(std::size_t plane, ColumnRange columns);

    // Adds some rows of a column that was reserved. Nothing if there are none.
    void add(std::size_t plane, int x, RowRange rows);

    // R_DrawPlanes
    void draw();

private:
    static constexpr RowRange kNoRows{.first = View::kHeight, .last = -1};

    struct Plane {
        math::Fixed height;
        std::string_view picture;
        int lightLevel = 0;
        // The columns reserved. At the start there are none
        int first = View::kWidth;
        int last = -1;
        std::array<RowRange, View::kWidth> rows{};
    };

    static Plane makePlane(math::Fixed height, std::string_view picture, int lightLevel);
    void drawSky(const Plane& plane);
    void drawFlat(const Plane& plane);
    void drawRow(const Plane& plane, const Flat& flat, int y, ColumnRange columns);

    const View* view_;
    const Graphics* graphics_;
    video::Screen* screen_;
    std::vector<Plane> planes_;
};

} // namespace doom::render
