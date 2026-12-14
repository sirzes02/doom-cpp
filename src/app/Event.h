// Ported from linuxdoom-1.10/d_event.h and doomdef.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>

namespace doom::app {

// A key. Letters, numbers and signs are their ASCII character, in lower case, and the others have these numbers. They
// come from the PC keyboard and Doom saves them in its settings file, so they cannot change.
using Key = std::uint8_t;

inline constexpr Key kKeyTab = 9;
inline constexpr Key kKeyEnter = 13;
inline constexpr Key kKeyEscape = 27;
inline constexpr Key kKeyBackspace = 127;
inline constexpr Key kKeyRightCtrl = 0x9d;
inline constexpr Key kKeyLeftArrow = 0xac;
inline constexpr Key kKeyUpArrow = 0xad;
inline constexpr Key kKeyRightArrow = 0xae;
inline constexpr Key kKeyDownArrow = 0xaf;
inline constexpr Key kKeyRightShift = 0xb6;
inline constexpr Key kKeyRightAlt = 0xb8;
inline constexpr Key kKeyF1 = 0xbb; // F2 to F10 follow it
inline constexpr Key kKeyF11 = 0xd7;
inline constexpr Key kKeyF12 = 0xd8;
inline constexpr Key kKeyPause = 0xff;

enum class EventType : std::uint8_t {
    KeyDown,
    KeyUp,
    Quit, // the window was closed. Not in the original
};

// Something the player did (event_t). The mouse will come with the game.
struct Event {
    EventType type = EventType::KeyDown;
    Key key = 0;
};

} // namespace doom::app
