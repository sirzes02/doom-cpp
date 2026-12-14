// Ported from linuxdoom-1.10/i_video.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "platform/Keys.h"

#include <cstdint>
#include <optional>

#include <SDL3/SDL.h>

#include "app/Event.h"

namespace doom::platform {

std::optional<app::Key> toKey(std::uint32_t sdlKey) {
    switch (sdlKey) {
    case SDLK_LEFT:
        return app::kKeyLeftArrow;
    case SDLK_RIGHT:
        return app::kKeyRightArrow;
    case SDLK_DOWN:
        return app::kKeyDownArrow;
    case SDLK_UP:
        return app::kKeyUpArrow;
    case SDLK_ESCAPE:
        return app::kKeyEscape;
    case SDLK_RETURN:
        return app::kKeyEnter;
    case SDLK_TAB:
        return app::kKeyTab;
    case SDLK_F11:
        return app::kKeyF11;
    case SDLK_F12:
        return app::kKeyF12;
    case SDLK_BACKSPACE:
    case SDLK_DELETE:
        return app::kKeyBackspace;
    case SDLK_PAUSE:
        return app::kKeyPause;
    case SDLK_KP_EQUALS:
        return app::Key{'='};
    case SDLK_KP_MINUS:
        return app::Key{'-'};
    // Doom does not tell the left one from the right one
    case SDLK_LSHIFT:
    case SDLK_RSHIFT:
        return app::kKeyRightShift;
    case SDLK_LCTRL:
    case SDLK_RCTRL:
        return app::kKeyRightCtrl;
    case SDLK_LALT:
    case SDLK_RALT:
    case SDLK_LGUI: // Command, the original's Meta
    case SDLK_RGUI:
        return app::kKeyRightAlt;
    default:
        break;
    }

    if (sdlKey >= SDLK_F1 && sdlKey <= SDLK_F10) {
        return static_cast<app::Key>(app::kKeyF1 + (sdlKey - SDLK_F1));
    }

    // SDL uses ASCII for these ones too, and letters are already in lower case
    if (sdlKey >= SDLK_SPACE && sdlKey <= SDLK_TILDE) {
        return static_cast<app::Key>(sdlKey);
    }

    return std::nullopt;
}

} // namespace doom::platform
