#include "app/ScreenPpm.h"

#include <cstdint>
#include <format>
#include <string>

#include "video/Palette.h"
#include "video/Screen.h"

namespace doom::app {

std::string screenToPpm(const video::Screen& screen, const video::Palette& palette) {
    std::string image = std::format("P6\n{} {}\n255\n", video::Screen::kWidth, video::Screen::kHeight);
    for (const std::uint8_t pixel : screen.pixels()) {
        const video::Color color = palette[pixel];
        image.push_back(static_cast<char>(color.red));
        image.push_back(static_cast<char>(color.green));
        image.push_back(static_cast<char>(color.blue));
    }
    return image;
}

} // namespace doom::app
