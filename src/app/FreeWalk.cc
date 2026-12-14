#include "app/FreeWalk.h"

#include "app/Event.h"
#include "app/Keyboard.h"
#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"

namespace doom::app {

namespace {

using math::Angle;
using math::Fixed;

// About what the player walks and turns in a tic
constexpr Fixed kSpeed = Fixed::fromInt(8);
constexpr Angle kTurn = Angle::fromRaw(640U << 16);

} // namespace

void FreeWalk::update(const Keyboard& keyboard) {
    if (keyboard.isDown(kKeyLeftArrow)) {
        angle_ = angle_ + kTurn;
    }

    if (keyboard.isDown(kKeyRightArrow)) {
        angle_ = angle_ - kTurn;
    }

    const Fixed stepX = kSpeed * math::cosine(angle_);
    const Fixed stepY = kSpeed * math::sine(angle_);

    if (keyboard.isDown(kKeyUpArrow)) {
        x_ = x_ + stepX;
        y_ = y_ + stepY;
    }

    if (keyboard.isDown(kKeyDownArrow)) {
        x_ = x_ - stepX;
        y_ = y_ - stepY;
    }
}

} // namespace doom::app
