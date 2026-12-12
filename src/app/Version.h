#pragma once

#include <string>

namespace doom::app {

// linuxdoom-1.10/doomdef.h: enum { VERSION = 110 };
inline constexpr int kVersion = 110;

// "1.10", as D_DoomMain prints it in the startup banner.
std::string versionText();

} // namespace doom::app
