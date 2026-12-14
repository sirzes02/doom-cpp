#pragma once

#include "app/Keyboard.h"
#include "math/Angle.h"
#include "math/Fixed.h"

namespace doom::app {

// Walks through the map with the arrow keys, and through its walls too. Not in the original: it lets us look around
// until there is a player.
class FreeWalk {
public:
    FreeWalk(math::Fixed x, math::Fixed y, math::Angle angle) : x_(x), y_(y), angle_(angle) {}

    // Moves one tic.
    void update(const Keyboard& keyboard);

    math::Fixed x() const { return x_; }
    math::Fixed y() const { return y_; }
    math::Angle angle() const { return angle_; }

private:
    math::Fixed x_;
    math::Fixed y_;
    math::Angle angle_;
};

} // namespace doom::app
