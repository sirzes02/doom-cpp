// Ported from linuxdoom-1.10/r_segs.c and r_things.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "render/WallPieces.h"

#include <cstddef>
#include <optional>
#include <ranges>

#include "math/Fixed.h"
#include "render/ColumnClipper.h"
#include "render/Draw.h"
#include "render/Planes.h"

namespace doom::render {

void WallPieces::drawTextures() {
    for (WallPiece& piece : pieces_ | std::views::reverse) {
        drawTexture(piece, piece.range);
    }
}

void WallPieces::drawTexture(WallPiece& piece, ColumnRange columns) {
    if (piece.texture == nullptr) {
        return;
    }

    for (int x = columns.first; x <= columns.last; ++x) {
        const int fromStart = x - piece.range.first;
        const auto i = static_cast<std::size_t>(fromStart);
        std::optional<int>& textureColumn = piece.textureColumns[i];
        if (!textureColumn) {
            continue;
        }

        const math::Fixed scale = piece.scale + math::Fixed::fromRaw(piece.step.raw() * fromStart);
        const RowRange& open = piece.open[i];
        drawMaskedColumn(*screen_, x, open.first, open.last,
                         {.posts = piece.texture->posts(*textureColumn),
                          .top = piece.textureTop,
                          .scale = scale,
                          .step = textureStep(scale),
                          .colors = graphics_->lights.forWall(piece.light, scale)});
        textureColumn.reset();
    }
}

} // namespace doom::render
