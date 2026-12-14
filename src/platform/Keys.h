// Ported from linuxdoom-1.10/i_video.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>
#include <optional>

#include "app/Event.h"

namespace doom::platform {

// Doom's key for one of SDL's (xlatekey). Empty if Doom does not use it.
std::optional<app::Key> toKey(std::uint32_t sdlKey);

} // namespace doom::platform
