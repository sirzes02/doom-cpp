// Ported from linuxdoom-1.10/p_tick.c and p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Level.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "play/InfoIds.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "play/Specials.h"

namespace doom::play {

Level::Level(Map loaded) : map(std::move(loaded)), objects(spawnObjects(map, random)) {
    spawnSpecials(*this);
}

MapObject& Level::player() {
    const auto found = std::ranges::find(objects, ObjectKind::Player, &MapObject::kind);

    if (found == objects.end()) {
        throw std::runtime_error("the map has no place for the player");
    }

    return *found;
}

void Level::update() {
    // In the original the things are thinkers too, the first ones of the list. They will be when they can move
    play::update(objects);
    thinkers.run(*this);
    updateSpecials(*this);
    ++tic;
}

} // namespace doom::play
