// Ported from linuxdoom-1.10/p_tick.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Thinker.h"

#include <memory>
#include <utility>

namespace doom::play {

void Thinkers::add(std::unique_ptr<Thinker> thinker) {
    list_.push_back(std::move(thinker));
}

void Thinkers::run(Level& level) {
    for (auto it = list_.begin(); it != list_.end();) {
        if ((*it)->isRemoved()) {
            it = list_.erase(it);
        } else {
            (*it)->think(level);
            ++it;
        }
    }
}

} // namespace doom::play
