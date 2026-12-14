// Ported from linuxdoom-1.10/r_things.c and r_main.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Sprites.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <ranges>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "render/Bsp.h"
#include "render/ColumnClipper.h"
#include "render/Draw.h"
#include "render/Planes.h"
#include "render/SpritePictures.h"
#include "render/View.h"
#include "render/WallPieces.h"

namespace doom::render {

using math::Angle;
using math::Fixed;

namespace {

// Which of the 8 sides of a thing is seen from a direction: 0 is its front
int rotationOf(const play::MapObject& object, Angle fromCamera) {
    constexpr Angle kHalfSide = Angle::fromRaw(math::kAngle45.raw() / 2);
    constexpr int kAngleToSide = 29;
    const Angle turned = fromCamera - object.angle + math::kAngle180 + kHalfSide;
    return static_cast<int>(turned.raw() >> kAngleToSide);
}

// If a point is at the front of a wall (R_PointOnSegSide). It is the same as with the line of a node
bool isInFront(Fixed x, Fixed y, const play::Seg& seg) {
    const auto toShort = [](Fixed value) { return static_cast<std::int16_t>(value.toInt()); };
    const wad::MapNode line{.x = toShort(seg.start->x),
                            .y = toShort(seg.start->y),
                            .dx = toShort(seg.end->x - seg.start->x),
                            .dy = toShort(seg.end->y - seg.start->y),
                            .boxes = {},
                            .children = {}};
    return sideOf(x, y, line) == 0;
}

// The column of the screen of a point `side` units to the right of the center
int columnOf(Fixed side, Fixed scale) {
    return (Fixed::fromInt(View::kCenterX) + (side * scale)).toInt();
}

} // namespace

void Sprites::add(const play::MapObject& object) {
    constexpr Fixed kNearest = Fixed::fromInt(4); // MINZ
    const Camera& camera = view_->camera();
    const Fixed dx = object.x - camera.x;
    const Fixed dy = object.y - camera.y;
    const Fixed cosine = math::cosine(camera.angle);
    const Fixed sine = math::sine(camera.angle);

    // How far it is towards the front, and to the right
    const Fixed distance = (dx * cosine) + (dy * sine);
    const Fixed side = (dx * sine) - (dy * cosine);
    if (distance < kNearest || std::abs(std::int64_t{side.raw()}) > std::int64_t{distance.raw()} * 4) {
        return;
    }

    const int rotation = rotationOf(object, view_->angleTo(object.x, object.y));
    const auto [picture, isFlipped] = graphics_->sprites.find(object.sprite, object.frame, rotation);

    const Fixed scale = View::kProjection / distance;
    const Fixed left = side - picture->left;
    const int first = columnOf(left, scale);
    const int last = columnOf(left + picture->width, scale) - 1;
    if (first >= View::kWidth || last < 0) {
        return;
    }

    // Flipped, it starts just before its right edge and goes back
    const Fixed width = Fixed::fromInt(1) / scale;
    const Fixed step = isFlipped ? -width : width;
    const Fixed start = isFlipped ? picture->width - Fixed::fromRaw(1) : Fixed{};
    const ColumnRange columns{.first = std::max(first, 0), .last = std::min(last, View::kWidth - 1)};
    const Fixed top = object.z + picture->top;

    sprites_.push_back({.picture = picture,
                        .x = object.x,
                        .y = object.y,
                        .bottom = object.z,
                        .top = top,
                        .columns = columns,
                        .scale = scale,
                        .firstColumn = start + Fixed::fromRaw(step.raw() * (columns.first - first)),
                        .step = step,
                        .colors = object.isBright ? graphics_->lights.full()
                                                  : graphics_->lights.forWall(object.sector->lightLevel / 16, scale)});
}

void Sprites::draw(WallPieces& walls) {
    // The ones at the same distance stay in their order (R_SortVisSprites)
    std::ranges::stable_sort(sprites_, {}, &Sprite::scale);

    for (const Sprite& sprite : sprites_) {
        drawSprite(sprite, walls);
    }

    walls.drawTextures();
}

// R_DrawSprite and R_DrawVisSprite
void Sprites::drawSprite(const Sprite& sprite, WallPieces& walls) {
    std::array<RowRange, View::kWidth> open{};

    for (WallPiece& wall : walls.all() | std::views::reverse) {
        const ColumnRange columns{.first = std::max(wall.range.first, sprite.columns.first),
                                  .last = std::min(wall.range.last, sprite.columns.last)};
        if (columns.first > columns.last) {
            continue;
        }

        // The wall is behind if all of it is farther away, or if only a part is and the thing is at its front
        const auto [smallest, largest] = std::minmax(wall.scale, wall.lastScale);
        if (largest < sprite.scale || (smallest < sprite.scale && isInFront(sprite.x, sprite.y, *wall.seg))) {
            walls.drawTexture(wall, columns);
            continue;
        }

        // The original uses the row -2 for "nothing hidden yet", but a very high floor can also be there. Then the
        // thing is seen through the wall, for a moment. Not here
        for (int x = columns.first; x <= columns.last; ++x) {
            const RowRange& left = wall.open[static_cast<std::size_t>(x - wall.range.first)];
            RowRange& rows = open[static_cast<std::size_t>(x)];
            if (sprite.bottom < wall.hidesBelow) {
                rows.last = std::min(rows.last, left.last);
            }
            if (sprite.top > wall.hidesOver) {
                rows.first = std::max(rows.first, left.first);
            }
        }
    }

    const Fixed step = sprite.step < Fixed{} ? -sprite.step : sprite.step;
    Fixed column = sprite.firstColumn;

    for (int x = sprite.columns.first; x <= sprite.columns.last; ++x) {
        const RowRange& rows = open[static_cast<std::size_t>(x)];
        drawMaskedColumn(*screen_, x, rows.first, rows.last,
                         {.posts = sprite.picture->columns.at(static_cast<std::size_t>(column.toInt())),
                          .top = sprite.top - view_->camera().z,
                          .scale = sprite.scale,
                          .step = step,
                          .colors = sprite.colors});
        column = column + sprite.step;
    }
}

} // namespace doom::render
