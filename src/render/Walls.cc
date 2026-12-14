// Ported from linuxdoom-1.10/r_bsp.c, r_main.c and r_segs.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Walls.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"
#include "play/Map.h"
#include "render/ColumnClipper.h"
#include "render/View.h"

namespace doom::render {

using math::Angle;
using math::Fixed;
using math::kAngle180;
using math::kAngle90;

namespace {

// The edges of a wall are rows with 12 bits of fraction (HEIGHTBITS), not the 16 of Fixed: they can be far above or
// below the screen, and need the room
constexpr int kRowBits = 12;
constexpr int kRowUnit = 1 << kRowBits;
constexpr int kFixedToRow = Fixed::kFractionBits - kRowBits;

constexpr std::uint8_t kCeilingColor = 5; // almost black
constexpr std::uint8_t kFloorColor = 76;  // dark brown

// The wall of a closed door is two sided, but there is no space between its floor and its ceiling
bool isSolid(const play::Seg& seg, const play::Sector& front) {
    const play::Sector* back = seg.backSector;
    return back == nullptr || back->ceilingHeight <= front.floorHeight || back->floorHeight >= front.ceilingHeight;
}

// A gray for the light of the sector. Like in the original, walls that go from east to west are a bit darker and those
// from north to south a bit lighter, so that corners can be seen
std::uint8_t colorOf(const play::Seg& seg, const play::Sector& front) {
    int light = front.lightLevel / 16;

    if (seg.start->y == seg.end->y) {
        --light;
    } else if (seg.start->x == seg.end->x) {
        ++light;
    }

    return static_cast<std::uint8_t>(110 - (2 * std::clamp(light, 0, 15))); // the grays go from 80 to 111, the darkest
}

// How large a wall is seen at a column (R_ScaleFromGlobalAngle): the projection divided by how far it is towards the
// front. `normal` is the direction the wall faces and `distance` how far its line is from the camera
Fixed scaleAt(const View& view, Angle columnAngle, Angle normal, Fixed distance) {
    constexpr Fixed kLargest = Fixed::fromInt(64);
    constexpr Fixed kSmallest = Fixed::fromRaw(256);
    const Angle direction = view.camera().angle + columnAngle;
    // They are cosines, but the original reads them as sines 90 degrees ahead. It matters: the table repeats its first
    // quarter at the end for the cosines, and some of those numbers are not exactly the same
    const Fixed numerator = View::kProjection * math::sine(direction - normal + kAngle90);
    const Fixed denominator = distance * math::sine(columnAngle + kAngle90);

    // So close that the division would overflow
    if (denominator.raw() <= numerator.toInt()) {
        return kLargest;
    }

    return std::clamp(numerator / denominator, kSmallest, kLargest);
}

// The row, with kRowBits of fraction, of something `height` above the camera
int rowOf(Fixed height, Fixed scale) {
    return (Fixed::fromInt(View::kCenterY).raw() >> kFixedToRow) -
           (Fixed::fromRaw(height.raw() >> kFixedToRow) * scale).raw();
}

// How much that row changes when the scale does
int rowStep(Fixed height, Fixed scaleStep) {
    return -(scaleStep * Fixed::fromRaw(height.raw() >> kFixedToRow)).raw();
}

} // namespace

void Walls::draw(const play::Map& map) {
    clipper_ = ColumnClipper{};

    for (const std::size_t number : map.bsp.nearToFar(view_->camera().x, view_->camera().y)) {
        if (clipper_.isFull()) {
            break;
        }

        const play::SubSector& subSector = map.subSectors.at(number);

        for (const play::Seg& seg : subSector.segs) {
            addSeg(seg, *subSector.sector);
        }
    }
}

// R_AddLine, the last part
void Walls::addSeg(const play::Seg& seg, const play::Sector& front) {
    const auto columns = columnsOf(seg);

    // What is behind a two sided line can be seen. Its steps come in the next lesson
    if (!columns || !isSolid(seg, front)) {
        return;
    }

    for (const ColumnRange part : clipper_.visibleParts(*columns)) {
        drawRange(seg, front, part);
    }

    clipper_.cover(*columns);
}

// R_AddLine, the first part
std::optional<ColumnRange> Walls::columnsOf(const play::Seg& seg) const {
    const Angle edge = view_->angleOf(0); // the left edge of the view, 45 degrees
    const Angle start = view_->angleTo(seg.start->x, seg.start->y);
    const Angle end = view_->angleTo(seg.end->x, seg.end->y);

    // Seen from its front, a seg goes from left to right
    const Angle span = start - end;

    if (span >= kAngle180) {
        return std::nullopt;
    }

    // From the center of the view, and cut at its edges
    Angle left = start - view_->camera().angle;
    Angle right = end - view_->camera().angle;

    if (left + edge > edge + edge) {
        if (left - edge >= span) {
            return std::nullopt;
        }

        left = edge;
    }

    if (edge - right > edge + edge) {
        if (-edge - right >= span) {
            return std::nullopt;
        }

        right = -edge;
    }

    const int first = view_->columnAt(left);
    const int last = view_->columnAt(right) - 1;

    if (first > last) {
        return std::nullopt; // between two columns
    }

    return ColumnRange{.first = first, .last = last};
}

// R_StoreWallRange and R_RenderSegLoop
void Walls::drawRange(const play::Seg& seg, const play::Sector& front, ColumnRange range) {
    // How far the line of the wall is, measured straight towards it
    const Angle normal = seg.angle + kAngle90;
    Angle offset = normal - view_->angleTo(seg.start->x, seg.start->y);

    if (offset > kAngle180) {
        offset = -offset;
    }

    offset = std::min(offset, kAngle90);
    const Fixed distance = view_->distanceTo(seg.start->x, seg.start->y) * math::sine(kAngle90 - offset);

    // The exact scale at both ends. In between it grows by the same amount in each column: no more divisions
    const Fixed scale = scaleAt(*view_, view_->angleOf(range.first), normal, distance);
    Fixed step;

    if (range.last > range.first) {
        const Fixed lastScale = scaleAt(*view_, view_->angleOf(range.last), normal, distance);
        step = Fixed::fromRaw((lastScale - scale).raw() / (range.last - range.first));
    }

    const Fixed ceiling = front.ceilingHeight - view_->camera().z;
    const Fixed floor = front.floorHeight - view_->camera().z;
    int top = rowOf(ceiling, scale);
    int bottom = rowOf(floor, scale);
    const std::uint8_t color = colorOf(seg, front);

    for (int x = range.first; x <= range.last; ++x) {
        const int firstRow = std::clamp((top + kRowUnit - 1) >> kRowBits, 0, View::kHeight);
        const int lastRow = std::clamp(bottom >> kRowBits, -1, View::kHeight - 1);
        screen_->fillColumn(x, 0, firstRow - 1, kCeilingColor);
        screen_->fillColumn(x, firstRow, lastRow, color);
        screen_->fillColumn(x, lastRow + 1, View::kHeight - 1, kFloorColor);
        top += rowStep(ceiling, step);
        bottom += rowStep(floor, step);
    }
}

} // namespace doom::render
