#include "app/FreeWalk.h"

#include "app/Event.h"
#include "app/Keyboard.h"
#include "math/Angle.h"
#include "math/Fixed.h"
#include "math/Tables.h"
#include "play/Level.h"
#include "play/MapObject.h"
#include "play/Movement.h"

namespace doom::app {

namespace {

using math::Angle;
using math::Fixed;

// About what the player walks and turns in a tic
constexpr Fixed kSpeed = Fixed::fromInt(8);
constexpr Angle kTurn = Angle::fromRaw(640U << 16);

} // namespace

void walk(play::Level& level, const Keyboard& keyboard) {
    play::MapObject& player = level.player();

    if (keyboard.isDown(kKeyLeftArrow)) {
        player.angle = player.angle + kTurn;
    }

    if (keyboard.isDown(kKeyRightArrow)) {
        player.angle = player.angle - kTurn;
    }

    const bool goesForward = keyboard.isDown(kKeyUpArrow);

    if (goesForward == keyboard.isDown(kKeyDownArrow)) {
        return;
    }

    const Fixed speed = goesForward ? kSpeed : -kSpeed;
    const Fixed x = player.x + (speed * math::cosine(player.angle));
    const Fixed y = player.y + (speed * math::sine(player.angle));

    // If it cannot go there, only to the north or the south, and if not, only to the east or the west. So it slides
    // along the walls that go in those directions. The original does it when nothing better works (P_SlideMove)
    if (!play::tryMove(level.map, player, x, y) && !play::tryMove(level.map, player, player.x, y)) {
        play::tryMove(level.map, player, x, player.y);
    }

    player.z = player.floorZ; // without weight, it goes down the steps at once
}

} // namespace doom::app
