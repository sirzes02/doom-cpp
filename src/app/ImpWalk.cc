#include "app/ImpWalk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

#include "app/Event.h"
#include "app/Keyboard.h"

namespace doom::app {

namespace {

constexpr int kSpeed = 2; // pixels per tic

// The imp seen from the front, in the four steps of its walk. Each one lasts 6 tics, as in the game (info.c)
constexpr std::array<std::string_view, 4> kSprites = {"TROOA1", "TROOB1", "TROOC1", "TROOD1"};
constexpr int kTicsPerSprite = 6;

} // namespace

void ImpWalk::update(const Keyboard& keyboard) {
    const int right =
        static_cast<int>(keyboard.isDown(kKeyRightArrow)) - static_cast<int>(keyboard.isDown(kKeyLeftArrow));
    const int down = static_cast<int>(keyboard.isDown(kKeyDownArrow)) - static_cast<int>(keyboard.isDown(kKeyUpArrow));
    if (right == 0 && down == 0) {
        walkedTics_ = 0;
        return;
    }
    // The limits keep the whole imp on the screen: a patch that does not fit is not drawn
    x_ = std::clamp(x_ + (right * kSpeed), 40, 280);
    y_ = std::clamp(y_ + (down * kSpeed), 70, 190);
    ++walkedTics_;
}

std::string_view ImpWalk::sprite() const {
    return kSprites[static_cast<std::size_t>(walkedTics_ / kTicsPerSprite) % kSprites.size()];
}

} // namespace doom::app
