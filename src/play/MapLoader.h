// Ported from linuxdoom-1.10/p_setup.h and p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <string_view>

#include "play/Map.h"
#include "wad/WadFile.h"

namespace doom::play {

// Reads a map, such as E1M1, and joins its pieces (P_SetupLevel). Throws std::runtime_error if it is not in the WAD or
// is damaged.
Map loadMap(const wad::WadFile& wad, std::string_view name);

} // namespace doom::play
