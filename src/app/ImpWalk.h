#pragma once

#include <string_view>

#include "app/Keyboard.h"

namespace doom::app {

// An imp that walks with the arrow keys. Not in the original: it lets us try the clock and the keyboard before there is
// a game.
class ImpWalk {
public:
    // Moves one tic.
    void update(const Keyboard& keyboard);

    // Where its feet are on the screen.
    int x() const { return x_; }
    int y() const { return y_; }

    // The lump with its picture.
    std::string_view sprite() const;

private:
    int x_ = 160;
    int y_ = 120;
    int walkedTics_ = 0;
};

} // namespace doom::app
