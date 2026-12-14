// Ported from linuxdoom-1.10/r_plane.c, r_sky.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Planes.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"
#include "render/Draw.h"
#include "render/View.h"

namespace doom::render {

using math::Angle;
using math::Fixed;
using math::kAngle90;

namespace {

// The sky of the first episode. The others will come with the rest of the maps
constexpr std::string_view kSkyTexture = "SKY1";

Fixed absolute(Fixed value) {
    return value < Fixed{} ? -value : value;
}

// How far a floor is seen at a row, for each unit it is under the eyes (yslope). It is measured at the middle of the
// pixel, so it is never infinite
Fixed rowSlope(int y) {
    constexpr Fixed kHalf = Fixed::fromRaw(0x8000);

    return View::kProjection / absolute(Fixed::fromInt(y - View::kCenterY) + kHalf);
}

// The sum of two numbers that may not fit. Only the lowest bits matter: flats are repeated every 64 units
std::uint32_t addWrapped(Fixed a, Fixed b) {
    return static_cast<std::uint32_t>(a.raw()) + static_cast<std::uint32_t>(b.raw());
}

} // namespace

Planes::Plane Planes::makePlane(Fixed height, std::string_view picture, int lightLevel) {
    Plane plane{.height = height, .picture = picture, .lightLevel = lightLevel};
    plane.rows.fill(kNoRows);

    return plane;
}

// The original stops the game if there are more than 128 planes. Here there is no limit
std::size_t Planes::find(Fixed height, std::string_view picture, int lightLevel) {
    // The whole sky is a single plane
    if (picture == kSkyFlat) {
        height = Fixed{};
        lightLevel = 0;
    }

    const auto found = std::ranges::find_if(planes_, [&](const Plane& plane) {
        return plane.height == height && plane.picture == picture && plane.lightLevel == lightLevel;
    });
    const auto number = static_cast<std::size_t>(found - planes_.begin());

    if (found == planes_.end()) {
        planes_.push_back(makePlane(height, picture, lightLevel));
    }

    return number;
}

std::size_t Planes::reserve(std::size_t plane, ColumnRange columns) {
    Plane& current = planes_.at(plane);
    bool isFree = true;

    for (int x = std::max(columns.first, current.first); x <= std::min(columns.last, current.last); ++x) {
        const RowRange& rows = current.rows[static_cast<std::size_t>(x)];
        isFree = isFree && rows.first > rows.last;
    }

    if (isFree) {
        current.first = std::min(current.first, columns.first);
        current.last = std::max(current.last, columns.last);

        return plane;
    }

    Plane other = makePlane(current.height, current.picture, current.lightLevel);
    other.first = columns.first;
    other.last = columns.last;
    planes_.push_back(other);

    return planes_.size() - 1;
}

void Planes::add(std::size_t plane, int x, RowRange rows) {
    if (rows.first <= rows.last) {
        planes_.at(plane).rows[static_cast<std::size_t>(x)] = rows;
    }
}

void Planes::draw() {
    for (const Plane& plane : planes_) {
        if (plane.picture == kSkyFlat) {
            drawSky(plane);
        } else if (plane.first <= plane.last) {
            drawFlat(plane);
        }
    }
}

// The sky is a wall that is infinitely far: it only moves when the camera turns, and it is always seen with its size
// and all its light. Its texture is seen 4 times in a whole turn
void Planes::drawSky(const Plane& plane) {
    constexpr int kAngleToColumn = 22; // ANGLETOSKYSHIFT
    const Texture* texture = graphics_->textures.find(kSkyTexture);

    for (int x = plane.first; x <= plane.last; ++x) {
        const RowRange& rows = plane.rows[static_cast<std::size_t>(x)];
        const Angle angle = view_->camera().angle + view_->angleOf(x);
        drawColumn(*screen_, x, rows.first, rows.last,
                   {.pixels = texture->column(static_cast<int>(angle.raw() >> kAngleToColumn)),
                    .top = Fixed::fromInt(View::kCenterY),
                    .step = Fixed::fromInt(1),
                    .colors = graphics_->lights.full()});
    }
}

// The plane is known by columns, but a floor is drawn by rows: all the points of a row are at the same distance. So it
// goes from left to right, remembering in which column each row started, and draws a row when it ends (R_MakeSpans)
void Planes::drawFlat(const Plane& plane) {
    const Flat& flat = graphics_->flats.find(plane.picture);
    std::array<int, View::kHeight> starts{};
    RowRange before = kNoRows;

    for (int x = plane.first; x <= plane.last + 1; ++x) {
        const RowRange now = x <= plane.last ? plane.rows[static_cast<std::size_t>(x)] : kNoRows;

        // The rows that were in the column before and are not in this one
        for (int y = before.first; y <= before.last; ++y) {
            if (y < now.first || y > now.last) {
                drawRow(plane, flat, y, {.first = starts[static_cast<std::size_t>(y)], .last = x - 1});
            }
        }
        // The rows that are in this one and were not before
        for (int y = now.first; y <= now.last; ++y) {
            if (y < before.first || y > before.last) {
                starts[static_cast<std::size_t>(y)] = x;
            }
        }
        before = now;
    }
}

// R_MapPlane
void Planes::drawRow(const Plane& plane, const Flat& flat, int y, ColumnRange columns) {
    const Camera& camera = view_->camera();
    // Towards the front, the same for all the row. Near the horizon it may not fit and become negative, like in the
    // original
    const Fixed distance = absolute(plane.height - camera.z) * rowSlope(y);

    // From a column to the next one, the point of the floor moves to the right of the camera
    const Angle right = camera.angle - kAngle90;
    const Fixed stepX = distance * (math::cosine(right) / View::kProjection);
    const Fixed stepY = distance * -(math::sine(right) / View::kProjection);

    // The point at the first column. The rows of a flat go from north to south, so y changes its sign
    const Angle columnAngle = view_->angleOf(columns.first);
    const Fixed length = distance * (Fixed::fromInt(1) / absolute(math::cosine(columnAngle)));
    const Angle direction = camera.angle + columnAngle;

    drawSpan(*screen_, y, columns.first, columns.last,
             {.pixels = flat,
              .x = addWrapped(camera.x, math::cosine(direction) * length),
              .y = addWrapped(-camera.y, -(math::sine(direction) * length)),
              .stepX = stepX,
              .stepY = stepY,
              .colors = graphics_->lights.forFloor(plane.lightLevel / 16, distance)});
}

} // namespace doom::render
