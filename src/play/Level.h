// Ported from linuxdoom-1.10/p_tick.c and p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <string>
#include <vector>

#include "math/Random.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "play/Player.h"
#include "play/Thinker.h"

namespace doom::play {

// A switch that is pressed, and will go back to how it was (button_t).
struct Button {
    Line* line = nullptr;
    std::string Side::* place = nullptr; // which of the textures of its side it is in
    std::string texture;                 // the one it had
    int tics = 0;                        // until it goes back
};

// A map that is being played, with all that lives in it. In the original these are global variables.
struct Level {
    Map map;
    math::Random random;               // the numbers of the simulation (P_Random)
    Thinkers thinkers;                 // the things are also here
    std::vector<Side*> scrollingSides; // their textures move all the time (linespeciallist)
    std::vector<Button> buttons;       // the switches that are pressed (buttonlist)
    int tic = 0;                       // how many have passed (leveltime)

    // Puts in the map its things and its special sectors (P_SetupLevel).
    explicit Level(Map loaded);

    // The body of the player has a pointer to it, so a level stays where it is
    Level(const Level&) = delete;
    Level& operator=(const Level&) = delete;
    Level(Level&&) = delete;
    Level& operator=(Level&&) = delete;
    ~Level() = default;

    // Puts a thing in the map. From now on it thinks, and it can be seen and hit.
    MapObject& add(const MapObject& object);

    // The one who plays. Throws std::runtime_error if the map does not have a place for it.
    Player& player();

    // One tic (P_Ticker).
    void update();

private:
    Player player_;
};

} // namespace doom::play
