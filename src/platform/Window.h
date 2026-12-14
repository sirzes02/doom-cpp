// Ported from linuxdoom-1.10/i_video.h and i_video.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "app/Event.h"
#include "video/Palette.h"
#include "video/Screen.h"

// SDL's types, named here so that whoever includes this file does not need SDL
struct SDL_Palette;
struct SDL_Renderer;
struct SDL_Texture;
struct SDL_Window;

namespace doom::platform {

// Turns SDL's video on while it exists.
class SdlVideo {
public:
    SdlVideo();
    ~SdlVideo();
    SdlVideo(const SdlVideo&) = delete;
    SdlVideo(SdlVideo&&) = delete;
    SdlVideo& operator=(const SdlVideo&) = delete;
    SdlVideo& operator=(SdlVideo&&) = delete;
};

// How std::unique_ptr frees each thing SDL creates.
struct SdlDeleter {
    void operator()(SDL_Palette* palette) const;
    void operator()(SDL_Renderer* renderer) const;
    void operator()(SDL_Texture* texture) const;
    void operator()(SDL_Window* window) const;
};

// The window of the game. Its functions throw std::runtime_error if SDL fails.
class Window {
public:
    explicit Window(const std::string& title);

    // The colors of the next screens (I_SetPalette).
    void setPalette(const doom::video::Palette& palette);

    // Shows a screen in the whole window (I_FinishUpdate).
    void show(const doom::video::Screen& screen);

    // What the player has done since the last call (I_StartTic).
    std::vector<app::Event> takeEvents();

private:
    // They are destroyed from the last one to the first, so the order matters
    SdlVideo video_;
    std::unique_ptr<SDL_Window, SdlDeleter> window_;
    std::unique_ptr<SDL_Renderer, SdlDeleter> renderer_;
    std::unique_ptr<SDL_Palette, SdlDeleter> palette_;
    std::unique_ptr<SDL_Texture, SdlDeleter> texture_;
};

} // namespace doom::platform
