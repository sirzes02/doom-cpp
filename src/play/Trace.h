// Ported from linuxdoom-1.10/p_maputl.c and p_local.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <vector>

#include "math/Fixed.h"
#include "play/BlockMap.h"
#include "play/Map.h"

namespace doom::play {

// A line of the map that a path crosses (intercept_t).
struct LineHit {
    math::Fixed fraction; // in which part of the path, from 0 to 1
    const Line* line = nullptr;
};

// The lines that are crossed when going straight from one point to another, the nearest first (P_PathTraverse). The
// original calls a function with each one; here it is a list. The things will come with the shots.
std::vector<LineHit> linesOnPath(const BlockMap& blocks, math::Fixed startX, math::Fixed startY, math::Fixed endX,
                                 math::Fixed endY);

} // namespace doom::play
