// Ported from linuxdoom-1.10/v_video.h, v_video.c and r_defs.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace doom::video {

// The start of a patch (patch_t), the format of every picture with transparent parts.
struct PatchHeader {
    int width = 0;
    int height = 0;
    // The point of the picture that goes where it is drawn. In a monster it is between its feet
    int left = 0;
    int top = 0;
};

PatchHeader readPatchHeader(std::span<const std::byte> patch);

// A picture of 320x200 pixels in memory, where each pixel is a position in a Palette.
class Screen {
public:
    static constexpr int kWidth = 320;
    static constexpr int kHeight = 200;

    // Row by row, from the top left corner.
    std::span<const std::uint8_t> pixels() const { return pixels_; }
    std::span<std::uint8_t> pixels() { return pixels_; }

    // Draws a patch over what there is (V_DrawPatch). One that does not fit entirely is ignored, like in the original.
    // Throws std::out_of_range if the patch is damaged.
    void drawPatch(int x, int y, std::span<const std::byte> patch);

    // Paints the rows from `top` to `bottom`, both included, of a column. Nothing if `top` is below `bottom`. They have
    // to be inside the screen.
    void fillColumn(int x, int top, int bottom, std::uint8_t color);

private:
    void drawColumn(int x, int y, std::span<const std::byte> patch, std::size_t offset);

    std::vector<std::uint8_t> pixels_ = std::vector<std::uint8_t>(std::size_t{kWidth} * kHeight);
};

} // namespace doom::video
