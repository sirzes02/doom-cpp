// Ported from linuxdoom-1.10/d_think.h and p_tick.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <list>
#include <memory>

namespace doom::play {

struct Level;

// Something that does its work once per tic: a light that blinks, a door that opens... (thinker_t). The original has a
// pointer to a function in the first field of each one, which is how C++ makes virtual functions.
class Thinker {
public:
    Thinker() = default;
    virtual ~Thinker() = default;
    Thinker(const Thinker&) = delete;
    Thinker& operator=(const Thinker&) = delete;
    Thinker(Thinker&&) = delete;
    Thinker& operator=(Thinker&&) = delete;

    virtual void think(Level& level) = 0;

    // It will not think again, and will be deleted when its turn comes: something may still be using it until then
    // (P_RemoveThinker).
    void remove() { isRemoved_ = true; }
    bool isRemoved() const { return isRemoved_; }

private:
    bool isRemoved_ = false;
};

// All the thinkers of a level. Their order matters: they take their random numbers in it.
class Thinkers {
public:
    // At the end (P_AddThinker).
    void add(std::unique_ptr<Thinker> thinker);

    // One tic. The ones that are added meanwhile also think in it (P_RunThinkers).
    void run(Level& level);

private:
    std::list<std::unique_ptr<Thinker>> list_;
};

} // namespace doom::play
