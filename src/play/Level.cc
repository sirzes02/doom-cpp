// Ported from linuxdoom-1.10/p_tick.c and p_setup.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Level.h"

#include <memory>
#include <stdexcept>
#include <utility>

#include "play/InfoIds.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "play/Player.h"
#include "play/Specials.h"
#include "play/Thinker.h"

namespace doom::play {

namespace {

// A thing is also a thinker. It is in one, instead of being one, so that it can still be copied
class ObjectThinker : public Thinker {
public:
    explicit ObjectThinker(const MapObject& object) : object_(object) {}

    MapObject& object() { return object_; }

    void think(Level& level) override {
        // P_RemoveMobj
        if (!play::update(level.map, object_)) {
            takeFromMap(level.map, object_);
            remove();
        }
    }

private:
    MapObject object_;
};

} // namespace

Level::Level(Map loaded) : map(std::move(loaded)) {
    for (const MapObject& object : spawnObjects(map, random)) {
        add(object);
    }

    spawnSpecials(*this);
}

MapObject& Level::add(const MapObject& object) {
    auto thinker = std::make_unique<ObjectThinker>(object);
    MapObject& added = thinker->object();
    thinkers.add(std::move(thinker));
    putInMap(map, added);

    if (added.kind == ObjectKind::Player) {
        added.player = &player_;
        player_.object = &added;
        player_.viewZ = added.z + player_.viewHeight; // until its first tic
    }

    return added;
}

Player& Level::player() {
    if (player_.object == nullptr) {
        throw std::runtime_error("the map has no place for the player");
    }

    return player_;
}

void Level::update() {
    if (player_.object != nullptr) {
        think(player_, *this);
    }

    thinkers.run(*this);
    updateSpecials(*this);
    ++tic;
}

} // namespace doom::play
