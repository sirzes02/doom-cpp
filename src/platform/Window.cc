// Ported from linuxdoom-1.10/i_video.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "platform/Window.h"

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "app/Event.h"
#include "platform/Keys.h"
#include "video/Palette.h"
#include "video/Screen.h"

namespace doom::platform {

namespace {

using video::Screen;

// The monitors of 1993 stretched the 320x200 pixels to a 4:3 picture, so the art is drawn to be seen as 320x240. The
// Linux version showed it without stretching
constexpr int kShowHeight = 240;
// How many times larger the window is at the start
constexpr int kScale = 3;

// Most SDL functions return false or a null pointer when they fail, and leave the reason in SDL_GetError
void check(bool succeeded) {
    if (!succeeded) {
        throw std::runtime_error(std::string("SDL: ") + SDL_GetError());
    }
}

} // namespace

SdlVideo::SdlVideo() {
    check(SDL_Init(SDL_INIT_VIDEO));
}

SdlVideo::~SdlVideo() {
    SDL_Quit();
}

void SdlDeleter::operator()(SDL_Palette* palette) const {
    SDL_DestroyPalette(palette);
}

void SdlDeleter::operator()(SDL_Renderer* renderer) const {
    SDL_DestroyRenderer(renderer);
}

void SdlDeleter::operator()(SDL_Texture* texture) const {
    SDL_DestroyTexture(texture);
}

void SdlDeleter::operator()(SDL_Window* window) const {
    SDL_DestroyWindow(window);
}

Window::Window(const std::string& title)
    : window_(SDL_CreateWindow(title.c_str(), Screen::kWidth * kScale, kShowHeight * kScale,
                               SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY)) {
    check(window_ != nullptr);
    renderer_.reset(SDL_CreateRenderer(window_.get(), nullptr));
    check(renderer_ != nullptr);
    // Wait for the monitor before each picture, instead of drawing as many as possible
    check(SDL_SetRenderVSync(renderer_.get(), 1));
    // Draw as if the window were 320x240. If it has another shape, SDL leaves black bars
    check(SDL_SetRenderLogicalPresentation(renderer_.get(), Screen::kWidth, kShowHeight,
                                           SDL_LOGICAL_PRESENTATION_LETTERBOX));

    // INDEX8: each pixel is a position in a palette, like in our Screen
    texture_.reset(SDL_CreateTexture(renderer_.get(), SDL_PIXELFORMAT_INDEX8, SDL_TEXTUREACCESS_STREAMING,
                                     Screen::kWidth, Screen::kHeight));
    check(texture_ != nullptr);
    check(SDL_SetTextureScaleMode(texture_.get(), SDL_SCALEMODE_PIXELART));
    palette_.reset(SDL_CreatePalette(static_cast<int>(video::Palette{}.size())));
    check(palette_ != nullptr);
    check(SDL_SetTexturePalette(texture_.get(), palette_.get()));
}

void Window::setPalette(const video::Palette& palette) {
    std::array<SDL_Color, video::Palette{}.size()> colors{};

    for (std::size_t i = 0; i < palette.size(); ++i) {
        colors[i] = {.r = palette[i].red, .g = palette[i].green, .b = palette[i].blue, .a = SDL_ALPHA_OPAQUE};
    }

    check(SDL_SetPaletteColors(palette_.get(), colors.data(), 0, static_cast<int>(colors.size())));
}

void Window::show(const video::Screen& screen) {
    // The last argument is how many bytes there are from one row to the next
    check(SDL_UpdateTexture(texture_.get(), nullptr, screen.pixels().data(), Screen::kWidth));
    check(SDL_RenderClear(renderer_.get()));
    check(SDL_RenderTexture(renderer_.get(), texture_.get(), nullptr, nullptr));
    check(SDL_RenderPresent(renderer_.get()));
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): there are only events while the window exists
std::vector<app::Event> Window::takeEvents() {
    std::vector<app::Event> events;
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            events.push_back({.type = app::EventType::Quit});
        } else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
            if (const auto key = toKey(event.key.key)) {
                events.push_back(
                    {.type = event.key.down ? app::EventType::KeyDown : app::EventType::KeyUp, .key = *key});
            }
        }
    }

    return events;
}

} // namespace doom::platform
