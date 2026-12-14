#pragma once

#include "app/Keyboard.h"
#include "play/Level.h"

namespace doom::app {

// Moves the player one tic with the arrow keys. Not in the original: it lets us walk until the player has its own
// movement, with its speed and its weight. The walls already stop it.
void walk(play::Level& level, const Keyboard& keyboard);

} // namespace doom::app
