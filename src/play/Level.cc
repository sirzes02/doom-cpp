// Ported from linuxdoom-1.10/p_tick.c and p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Level.h"

#include <utility>

#include "play/Map.h"
#include "play/MapObject.h"
#include "play/Specials.h"

namespace doom::play {

Level::Level(Map loaded) : map(std::move(loaded)), objects(spawnObjects(map, random)) {
    spawnSpecials(*this);
}

void Level::update() {
    // In the original the things are thinkers too, the first ones of the list. They will be when they can move
    play::update(objects);
    thinkers.run(*this);
    updateSpecials(*this);
    ++tic;
}

} // namespace doom::play
