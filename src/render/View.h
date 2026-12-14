// Ported from linuxdoom-1.10/r_main.h and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "video/Screen.h"

namespace doom::render {

// Where the player's eyes are and the direction they look in.
struct Camera {
    math::Fixed x;
    math::Fixed y;
    math::Fixed z;
    math::Angle angle;
};

// Some columns of the screen in a row, both ends included (cliprange_t).
struct ColumnRange {
    int first = 0;
    int last = 0;
};

// Turns points of the map into columns of the screen. It sees 90 degrees, 45 to each side.
class View {
public:
    static constexpr int kWidth = video::Screen::kWidth;
    static constexpr int kHeight = video::Screen::kHeight;
    static constexpr int kCenterX = kWidth / 2;
    static constexpr int kCenterY = kHeight / 2;
    // How large, in pixels, a wall of size 1 is seen at distance 1 (projection). It is what makes the view 90 degrees
    static constexpr math::Fixed kProjection = math::Fixed::fromInt(kCenterX);

    View();

    void setCamera(const Camera& camera) { camera_ = camera; }
    const Camera& camera() const { return camera_; }

    // The direction of a point of the map from the camera (R_PointToAngle).
    math::Angle angleTo(math::Fixed x, math::Fixed y) const;

    // How far it is (R_PointToDist).
    math::Fixed distanceTo(math::Fixed x, math::Fixed y) const;

    // The column where something is seen at an angle from the center of the view, positive to the left, from -90 to
    // 90 degrees, 90 not included (viewangletox). Outside the view it is 0 or kWidth.
    int columnAt(math::Angle angle) const;

    // The angle of a column from the center of the view (xtoviewangle). Column kWidth is the right edge.
    math::Angle angleOf(int column) const { return columnAngles_[static_cast<std::size_t>(column)]; }

    // The columns between two directions of the map, from left to right and less than half a turn apart, cut at the
    // edges of the screen. Nothing if they are out of view or fall between two columns.
    std::optional<ColumnRange> columnsBetween(math::Angle start, math::Angle end) const;

private:
    // Half a turn, in fine angles
    static constexpr std::size_t kHalfTurn = 4096;

    Camera camera_;
    std::array<int, kHalfTurn> angleColumns_{};
    std::array<math::Angle, kWidth + 1> columnAngles_{};
};

} // namespace doom::render
