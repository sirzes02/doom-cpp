#pragma once

#include <string>

#include "video/Palette.h"
#include "video/Screen.h"

namespace doom::app {

// The screen as a PPM image: a short text header and 3 bytes per pixel. Not in the original: it lets us see the screen
// before there is a window.
std::string screenToPpm(const video::Screen& screen, const video::Palette& palette);

} // namespace doom::app
