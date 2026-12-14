// Ported from linuxdoom-1.10/r_bsp.c, r_main.c and r_segs.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Walls.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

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

constexpr std::uint8_t kSkyColor = 195; // light blue
constexpr std::string_view kSky = "F_SKY1";
constexpr std::string_view kNoTexture = "-";

// The wall of a closed door is two sided, but there is no space between its floor and its ceiling
bool isSolid(const play::Seg& seg, const play::Sector& front) {
    const play::Sector* back = seg.backSector;
    return back == nullptr || back->ceilingHeight <= front.floorHeight || back->floorHeight >= front.ceilingHeight;
}

// From 0, dark, to 15
int lightOf(const play::Sector& sector) {
    return std::clamp(sector.lightLevel / 16, 0, 15);
}

bool hasSky(const play::Sector& sector) {
    return sector.ceilingPicture == kSky;
}

// A gray for the light of the sector. Like in the original, walls that go from east to west are a bit darker and those
// from north to south a bit lighter, so that corners can be seen
std::uint8_t wallColor(const play::Seg& seg, const play::Sector& front) {
    int light = front.lightLevel / 16;

    if (seg.start->y == seg.end->y) {
        --light;
    } else if (seg.start->x == seg.end->x) {
        ++light;
    }

    return static_cast<std::uint8_t>(110 - (2 * std::clamp(light, 0, 15))); // the grays go from 80 to 111, the darkest
}

std::uint8_t floorColor(const play::Sector& sector) {
    return static_cast<std::uint8_t>(79 - lightOf(sector)); // the browns go from 64 to 79, the darkest
}

std::uint8_t ceilingColor(const play::Sector& sector) {
    return hasSky(sector) ? kSkyColor : static_cast<std::uint8_t>(143 - lightOf(sector)); // and others, from 128 to 143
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

// An edge of a wall: a straight line on the screen, that goes up or down by the same amount in each column
struct Edge {
    int row = 0; // with kRowBits of fraction
    int step = 0;

    // `height` is from the camera, positive above it
    Edge(Fixed height, Fixed scale, Fixed scaleStep) {
        const Fixed shifted = Fixed::fromRaw(height.raw() >> kFixedToRow);
        row = (Fixed::fromInt(View::kCenterY).raw() >> kFixedToRow) - (shifted * scale).raw();
        step = -(scaleStep * shifted).raw();
    }

    // The first whole row under the edge, and the last one over it
    int rowUnder() const { return (row + kRowUnit - 1) >> kRowBits; }
    int rowOver() const { return row >> kRowBits; }
    void next() { row += step; }
};

// What has to be drawn of a seg, with its heights measured from the camera
struct Parts {
    Fixed top;    // the ceiling in front (worldtop)
    Fixed bottom; // the floor in front (worldbottom)
    Fixed high;   // the ceiling behind (worldhigh)
    Fixed low;    // the floor behind (worldlow)
    bool hasMiddle = false;
    bool hasUpper = false;
    bool hasLower = false;
    // If the ceiling and the floor in front end at this line
    bool marksCeiling = true;
    bool marksFloor = true;
};

// The decisions of R_StoreWallRange
Parts partsOf(const play::Seg& seg, const play::Sector& front, Fixed eyes) {
    Parts parts;
    parts.top = front.ceilingHeight - eyes;
    parts.bottom = front.floorHeight - eyes;

    if (seg.backSector == nullptr) {
        parts.hasMiddle = seg.side->middleTexture != kNoTexture;
    } else {
        const play::Sector& back = *seg.backSector;
        parts.high = back.ceilingHeight - eyes;
        parts.low = back.floorHeight - eyes;

        // Outdoors, the sky goes on behind a lower ceiling instead of showing a wall
        if (hasSky(front) && hasSky(back)) {
            parts.top = parts.high;
        }

        parts.hasUpper = parts.high < parts.top && seg.side->topTexture != kNoTexture;
        parts.hasLower = parts.low > parts.bottom && seg.side->bottomTexture != kNoTexture;
        const bool isOtherLight = back.lightLevel != front.lightLevel;
        const bool isClosed = isSolid(seg, front);
        parts.marksCeiling =
            parts.high != parts.top || back.ceilingPicture != front.ceilingPicture || isOtherLight || isClosed;
        parts.marksFloor =
            parts.low != parts.bottom || back.floorPicture != front.floorPicture || isOtherLight || isClosed;
    }

    // A floor above the eyes cannot be seen, and neither can a ceiling below them
    if (front.floorHeight >= eyes) {
        parts.marksFloor = false;
    }

    if (front.ceilingHeight <= eyes && !hasSky(front)) {
        parts.marksCeiling = false;
    }

    return parts;
}

} // namespace

void Walls::draw(const play::Map& map) {
    clipper_ = ColumnClipper{};
    open_.fill(RowRange{});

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

    if (!columns) {
        return;
    }

    for (const ColumnRange part : clipper_.visibleParts(*columns)) {
        drawRange(seg, front, part);
    }

    // What is behind a window can be seen. The original also skips here the lines with the same on both sides, used as
    // triggers: there is nothing to draw in them
    if (isSolid(seg, front)) {
        clipper_.cover(*columns);
    }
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

    const Parts parts = partsOf(seg, front, view_->camera().z);
    Edge top(parts.top, scale, step);
    Edge bottom(parts.bottom, scale, step);
    Edge high(parts.high, scale, step);
    Edge low(parts.low, scale, step);
    const std::uint8_t color = wallColor(seg, front);

    for (int x = range.first; x <= range.last; ++x) {
        RowRange& open = open_[static_cast<std::size_t>(x)];
        const int first = std::max(top.rowUnder(), open.first);
        const int last = std::min(bottom.rowOver(), open.last);

        if (parts.marksCeiling) {
            screen_->fillColumn(x, open.first, std::min(first - 1, open.last), ceilingColor(front));
        }

        if (parts.marksFloor) {
            screen_->fillColumn(x, std::max(last + 1, open.first), open.last, floorColor(front));
        }

        if (parts.hasMiddle) {
            screen_->fillColumn(x, first, last, color);
        }

        // What is farther away can only be seen between the upper wall and the step
        if (parts.hasUpper) {
            const int end = std::min(high.rowOver(), open.last);
            screen_->fillColumn(x, first, end, color);
            open.first = std::max(first, end + 1);
        } else if (parts.marksCeiling) {
            open.first = first;
        }

        if (parts.hasLower) {
            const int start = std::max(low.rowUnder(), open.first);
            screen_->fillColumn(x, start, last, color);
            open.last = std::min(last, start - 1);
        } else if (parts.marksFloor) {
            open.last = last;
        }

        top.next();
        bottom.next();
        high.next();
        low.next();
    }
}

} // namespace doom::render
