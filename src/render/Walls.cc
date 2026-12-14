// Ported from linuxdoom-1.10/r_bsp.c, r_main.c and r_segs.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/Walls.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <vector>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"
#include "play/Map.h"
#include "render/ColumnClipper.h"
#include "render/Draw.h"
#include "render/Lights.h"
#include "render/Planes.h"
#include "render/Textures.h"
#include "render/View.h"
#include "render/WallPieces.h"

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

// The wall of a closed door is two sided, but there is no space between its floor and its ceiling
bool isSolid(const play::Seg& seg, const play::Sector& front) {
    const play::Sector* back = seg.backSector;
    return back == nullptr || back->ceilingHeight <= front.floorHeight || back->floorHeight >= front.ceilingHeight;
}

bool hasSky(const play::Sector& sector) {
    return sector.ceilingPicture == kSkyFlat;
}

// The light of a wall. Those that go from east to west are a bit darker and those from north to south a bit lighter, so
// that corners can be seen
int wallLight(const play::Seg& seg, const play::Sector& front) {
    const int light = front.lightLevel / 16;

    if (seg.start->y == seg.end->y) {
        return light - 1;
    }

    if (seg.start->x == seg.end->x) {
        return light + 1;
    }

    return light;
}

// How large a wall is seen at a column (R_ScaleFromGlobalAngle): the projection divided by how far it is towards the
// front. `normal` is the direction the wall faces and `distance` how far its line is from the camera
Fixed scaleAt(const View& view, Angle columnAngle, Angle normal, Fixed distance) {
    constexpr Fixed kLargest = Fixed::fromInt(64);
    constexpr Fixed kSmallest = Fixed::fromRaw(256);
    const Angle direction = view.camera().angle + columnAngle;
    const Angle fromWall = direction - normal + kAngle90;
    // The first column can be a bit past the end of the wall, more than 180 degrees. The original reads there before
    // the start of its sines, where it has the tangents
    const Fixed sine = fromWall < kAngle180 ? math::sine(fromWall) : math::tangent(fromWall - kAngle180 - kAngle90);
    const Fixed numerator = View::kProjection * sine;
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

// One of the three pieces of wall a seg can have. Without texture, it is not drawn
struct Tier {
    const Texture* texture = nullptr;
    Fixed textureTop; // where the first row of the texture goes
};

// What has to be drawn of a seg, with its heights measured from the camera
struct Parts {
    Fixed top;    // the ceiling in front (worldtop)
    Fixed bottom; // the floor in front (worldbottom)
    Fixed high;   // the ceiling behind (worldhigh)
    Fixed low;    // the floor behind (worldlow)
    Tier middle;
    Tier upper;
    Tier lower;
    Tier masked; // the texture with holes between two sectors
    // If the ceiling and the floor in front end at this line
    bool marksCeiling = true;
    bool marksFloor = true;
};

// The part of partsOf for a line with two sides
void addOpening(Parts& parts, const play::Seg& seg, const play::Sector& front, Fixed eyes, const Textures& textures) {
    const play::Sector& back = *seg.backSector;
    const play::Side& side = *seg.side;
    parts.high = back.ceilingHeight - eyes;
    parts.low = back.floorHeight - eyes;

    // Outdoors, the sky goes on behind a lower ceiling instead of showing a wall
    if (hasSky(front) && hasSky(back)) {
        parts.top = parts.high;
    }

    if (parts.high < parts.top) {
        parts.upper.texture = textures.find(side.topTexture);
        // It normally starts from below, so that it moves with the ceiling behind: a door
        if ((seg.line->flags & play::Line::kUpperFromTop) != 0) {
            parts.upper.textureTop = parts.top;
        } else if (parts.upper.texture != nullptr) {
            parts.upper.textureTop = parts.high + parts.upper.texture->height();
        }
    }
    if (parts.low > parts.bottom) {
        parts.lower.texture = textures.find(side.bottomTexture);
        // From the ceiling in front, to go on with the wall next to it
        const bool isFromBottom = (seg.line->flags & play::Line::kLowerFromBottom) != 0;
        parts.lower.textureTop = isFromBottom ? parts.top : parts.low;
    }

    // It is drawn only once, not repeated up to the ceiling: it hangs from the lowest one or stands on the highest
    // floor. Nothing can be seen through a closed door
    if (!isSolid(seg, front)) {
        parts.masked.texture = textures.find(side.middleTexture);
        parts.masked.textureTop = std::min(front.ceilingHeight, back.ceilingHeight) - eyes;
        if (parts.masked.texture != nullptr && (seg.line->flags & play::Line::kLowerFromBottom) != 0) {
            parts.masked.textureTop =
                std::max(front.floorHeight, back.floorHeight) + parts.masked.texture->height() - eyes;
        }
    }

    const bool isOtherLight = back.lightLevel != front.lightLevel;
    const bool isClosed = isSolid(seg, front);
    parts.marksCeiling =
        parts.high != parts.top || back.ceilingPicture != front.ceilingPicture || isOtherLight || isClosed;
    parts.marksFloor = parts.low != parts.bottom || back.floorPicture != front.floorPicture || isOtherLight || isClosed;
}

// The decisions of R_StoreWallRange
Parts partsOf(const play::Seg& seg, const play::Sector& front, Fixed eyes, const Textures& textures) {
    Parts parts;
    parts.top = front.ceilingHeight - eyes;
    parts.bottom = front.floorHeight - eyes;

    if (seg.backSector != nullptr) {
        addOpening(parts, seg, front, eyes, textures);
    } else {
        parts.middle.texture = textures.find(seg.side->middleTexture);
        parts.middle.textureTop = parts.top;
        if (parts.middle.texture != nullptr && (seg.line->flags & play::Line::kLowerFromBottom) != 0) {
            parts.middle.textureTop = parts.bottom + parts.middle.texture->height();
        }
    }

    for (Tier* tier : {&parts.middle, &parts.upper, &parts.lower, &parts.masked}) {
        tier->textureTop = tier->textureTop + seg.side->rowOffset;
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

// Which things the wall can hide, if they are behind it: everything, if it is solid; with a step, what is under the
// floor in front; with a lower ceiling, what is over it
void setSilhouette(WallPiece& piece, const play::Sector& front, Fixed eyes) {
    const play::Sector* back = piece.seg->backSector;
    const bool hidesAll = isSolid(*piece.seg, front);
    const bool hasHoles = piece.texture != nullptr;

    if (!hidesAll && front.floorHeight > back->floorHeight) {
        piece.hidesBelow = front.floorHeight;
    } else if (hidesAll || hasHoles || back->floorHeight > eyes) {
        piece.hidesBelow = WallPiece::kHighest;
    }

    if (!hidesAll && front.ceilingHeight < back->ceilingHeight) {
        piece.hidesOver = front.ceilingHeight;
    } else if (hidesAll || hasHoles || back->ceilingHeight < eyes) {
        piece.hidesOver = WallPiece::kLowest;
    }
}

// The column of the texture that is seen in a direction, measured from the one that goes straight to the wall.
// `offset` is the column in that one and `distance` how far it is
int textureColumn(Angle direction, Fixed distance, Fixed offset) {
    // Along the wall, and past its end. The original reads outside its table here
    if (direction + kAngle90 >= kAngle180) {
        return offset.toInt();
    }

    // The subtraction may not fit in 32 bits. Only the lowest ones matter: the texture is repeated
    const std::int64_t column = std::int64_t{offset.raw()} - (math::tangent(direction) * distance).raw();
    return static_cast<int>(column >> Fixed::kFractionBits);
}

} // namespace

void Walls::draw(const play::Map& map, std::span<const play::MapObject> objects) {
    clipper_ = ColumnClipper{};
    open_.fill(RowRange{});
    planes_.clear();
    wallPieces_.clear();
    sprites_.clear();
    std::vector<bool> isSectorSeen(map.sectors.size()); // a sector can have several subsectors

    for (const std::size_t number : map.bsp.nearToFar(view_->camera().x, view_->camera().y)) {
        if (clipper_.isFull()) {
            break;
        }

        const play::SubSector& subSector = map.subSectors.at(number);

        const play::Sector& sector = *subSector.sector;
        floorPlane_ = planes_.find(sector.floorHeight, sector.floorPicture, sector.lightLevel);
        ceilingPlane_ = planes_.find(sector.ceilingHeight, sector.ceilingPicture, sector.lightLevel);

        // R_AddSprites. The last thing that came into the sector goes first
        const auto sectorNumber = static_cast<std::size_t>(&sector - map.sectors.data());
        if (!isSectorSeen[sectorNumber]) {
            isSectorSeen[sectorNumber] = true;
            for (const play::MapObject& object : objects | std::views::reverse) {
                if (object.sector == &sector) {
                    sprites_.add(object);
                }
            }
        }

        for (const play::Seg& seg : subSector.segs) {
            addSeg(seg, sector);
        }
    }

    planes_.draw();
    sprites_.draw(wallPieces_);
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
    const Angle toStart = normal - view_->angleTo(seg.start->x, seg.start->y);
    const Angle offset = std::min(toStart > kAngle180 ? -toStart : toStart, kAngle90);
    const Fixed startDistance = view_->distanceTo(seg.start->x, seg.start->y);
    const Fixed distance = startDistance * math::sine(kAngle90 - offset);

    // How far along the wall is the point in front of the camera: the column of the texture there
    const Fixed alongWall = startDistance * math::sine(offset);
    const Fixed textureOffset = (toStart < kAngle180 ? -alongWall : alongWall) + seg.side->textureOffset + seg.offset;

    // The exact scale at both ends. In between it grows by the same amount in each column: no more divisions
    Fixed scale = scaleAt(*view_, view_->angleOf(range.first), normal, distance);
    Fixed lastScale = scale;
    Fixed step;

    if (range.last > range.first) {
        lastScale = scaleAt(*view_, view_->angleOf(range.last), normal, distance);
        step = Fixed::fromRaw((lastScale - scale).raw() / (range.last - range.first));
    }

    const Parts parts = partsOf(seg, front, view_->camera().z, graphics_->textures);
    const int light = wallLight(seg, front);

    if (parts.marksCeiling) {
        ceilingPlane_ = planes_.reserve(ceilingPlane_, range);
    }

    if (parts.marksFloor) {
        floorPlane_ = planes_.reserve(floorPlane_, range);
    }

    WallPiece piece;
    piece.seg = &seg;
    piece.range = range;
    piece.scale = scale;
    piece.lastScale = lastScale;
    piece.step = step;
    piece.texture = parts.masked.texture;
    piece.textureTop = parts.masked.textureTop;
    piece.light = light;
    setSilhouette(piece, front, view_->camera().z);
    const bool hidesAll = isSolid(seg, front);

    Edge top(parts.top, scale, step);
    Edge bottom(parts.bottom, scale, step);
    Edge high(parts.high, scale, step);
    Edge low(parts.low, scale, step);

    for (int x = range.first; x <= range.last; ++x) {
        RowRange& open = open_[static_cast<std::size_t>(x)];
        const int first = std::max(top.rowUnder(), open.first);
        const int last = std::min(bottom.rowOver(), open.last);

        if (parts.marksCeiling) {
            planes_.add(ceilingPlane_, x, {.first = open.first, .last = std::min(first - 1, open.last)});
        }

        if (parts.marksFloor) {
            planes_.add(floorPlane_, x, {.first = std::max(last + 1, open.first), .last = open.last});
        }

        const int column = textureColumn(view_->camera().angle + view_->angleOf(x) - normal, distance, textureOffset);
        const ColorMap colors = graphics_->lights.forWall(light, scale);
        const auto drawTier = [&](const Tier& tier, int firstRow, int lastRow) {
            drawColumn(*screen_, x, firstRow, lastRow,
                       {.pixels = tier.texture->column(column),
                        .top = tier.textureTop,
                        .step = textureStep(scale),
                        .colors = colors});
        };

        if (parts.middle.texture != nullptr) {
            drawTier(parts.middle, first, last);
        }

        // What is farther away can only be seen between the upper wall and the step
        if (parts.upper.texture != nullptr) {
            const int end = std::min(high.rowOver(), open.last);
            drawTier(parts.upper, first, end);
            open.first = std::max(first, end + 1);
        } else if (parts.marksCeiling) {
            open.first = first;
        }

        if (parts.lower.texture != nullptr) {
            const int start = std::max(low.rowUnder(), open.first);
            drawTier(parts.lower, start, last);
            open.last = std::min(last, start - 1);
        } else if (parts.marksFloor) {
            open.last = last;
        }

        piece.open.push_back(hidesAll ? RowRange{.first = View::kHeight, .last = -1} : open);
        if (piece.texture != nullptr) {
            piece.textureColumns.emplace_back(column);
        }

        scale = scale + step;
        top.next();
        bottom.next();
        high.next();
        low.next();
    }

    wallPieces_.add(std::move(piece));
}

} // namespace doom::render
