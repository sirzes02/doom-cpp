// Ported from linuxdoom-1.10/g_game.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "game/Controls.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "app/Event.h"
#include "app/Keyboard.h"
#include "play/Player.h"

namespace doom::game {

namespace {

// Walking and running
constexpr std::array kForward = {25, 50};
constexpr std::array kSide = {24, 40};
constexpr std::array kTurn = {640, 1280};
constexpr int kSlowTurn = 320;

// The keys of the original. They will be in a menu
constexpr app::Key kRun = app::kKeyRightShift;
constexpr app::Key kStrafe = app::kKeyRightAlt; // the arrows move it to the sides, and do not turn it
constexpr app::Key kStrafeLeft = ',';
constexpr app::Key kStrafeRight = '.';
constexpr app::Key kUse = ' ';

// 1, -1 or 0 if there is none, or both
int direction(const app::Keyboard& keyboard, app::Key positive, app::Key negative) {
    return (keyboard.isDown(positive) ? 1 : 0) - (keyboard.isDown(negative) ? 1 : 0);
}

} // namespace

play::TicCommand Controls::read(const app::Keyboard& keyboard) {
    constexpr int kSlowTurnTics = 6; // SLOWTURNTICS

    const std::size_t speed = keyboard.isDown(kRun) ? 1 : 0;
    const bool strafes = keyboard.isDown(kStrafe);
    const bool turns = keyboard.isDown(app::kKeyLeftArrow) || keyboard.isDown(app::kKeyRightArrow);

    // It starts to turn slowly, to aim better
    turnTics_ = turns ? turnTics_ + 1 : 0;
    const int turn = turnTics_ < kSlowTurnTics ? kSlowTurn : kTurn.at(speed);

    const int arrows = direction(keyboard, app::kKeyRightArrow, app::kKeyLeftArrow);
    const int forward = direction(keyboard, app::kKeyUpArrow, app::kKeyDownArrow) * kForward.at(speed);
    const int side = (direction(keyboard, kStrafeRight, kStrafeLeft) + (strafes ? arrows : 0)) * kSide.at(speed);

    // Not more than running forward (MAXPLMOVE), with the two ways of going to a side at once
    return {.forward = static_cast<std::int8_t>(forward),
            .side = static_cast<std::int8_t>(std::clamp(side, -kForward[1], kForward[1])),
            .turn = static_cast<std::int16_t>(strafes ? 0 : -arrows * turn),
            .use = keyboard.isDown(kUse)};
}

} // namespace doom::game
