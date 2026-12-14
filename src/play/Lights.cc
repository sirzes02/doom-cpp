// Ported from linuxdoom-1.10/p_lights.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Lights.h"

#include <memory>

#include "play/Level.h"
#include "play/Map.h"
#include "play/Specials.h"
#include "play/Thinker.h"

namespace doom::play {

namespace {

// T_LightFlash
class Flash : public Thinker {
public:
    Flash(Sector& sector, int tics)
        : sector_(&sector), high_(sector.lightLevel), low_(lowestLightAround(sector)), tics_(tics) {}

    void think(Level& level) override {
        if (--tics_ != 0) {
            return;
        }

        // The numbers are masks: up to 8 tics off and, when it is on, 1 or 65
        if (sector_->lightLevel == high_) {
            sector_->lightLevel = low_;
            tics_ = (level.random.next() & 7) + 1;
        } else {
            sector_->lightLevel = high_;
            tics_ = (level.random.next() & 64) + 1;
        }
    }

private:
    Sector* sector_;
    int high_;
    int low_;
    int tics_; // until the next change
};

// T_StrobeFlash
class Strobe : public Thinker {
public:
    Strobe(Sector& sector, int darkTics, int tics)
        : sector_(&sector), high_(sector.lightLevel), low_(lowestLightAround(sector)), darkTics_(darkTics),
          tics_(tics) {
        // With the same light all around, it goes completely dark
        if (low_ == high_) {
            low_ = 0;
        }
    }

    void think(Level& /*level*/) override {
        constexpr int kBrightTics = 5; // STROBEBRIGHT

        if (--tics_ != 0) {
            return;
        }

        if (sector_->lightLevel == low_) {
            sector_->lightLevel = high_;
            tics_ = kBrightTics;
        } else {
            sector_->lightLevel = low_;
            tics_ = darkTics_;
        }
    }

private:
    Sector* sector_;
    int high_;
    int low_;
    int darkTics_;
    int tics_;
};

// T_Glow
class Glow : public Thinker {
public:
    explicit Glow(Sector& sector) : sector_(&sector), high_(sector.lightLevel), low_(lowestLightAround(sector)) {}

    void think(Level& /*level*/) override {
        constexpr int kSpeed = 8; // GLOWSPEED
        const int next = sector_->lightLevel + (isGoingUp_ ? kSpeed : -kSpeed);

        // At the ends it waits for a tic and turns
        if (isGoingUp_ ? next >= high_ : next <= low_) {
            isGoingUp_ = !isGoingUp_;
        } else {
            sector_->lightLevel = next;
        }
    }

private:
    Sector* sector_;
    int high_;
    int low_;
    bool isGoingUp_ = false;
};

// T_FireFlicker
class FireFlicker : public Thinker {
public:
    explicit FireFlicker(Sector& sector)
        : sector_(&sector), high_(sector.lightLevel), low_(lowestLightAround(sector) + 16) {}

    void think(Level& level) override {
        if (--tics_ != 0) {
            return;
        }

        const int amount = (level.random.next() & 3) * 16;
        // The original compares with the light of now, not with the highest one: after a dark moment, it is easier to
        // have another
        sector_->lightLevel = sector_->lightLevel - amount < low_ ? low_ : high_ - amount;
        tics_ = kTics;
    }

private:
    static constexpr int kTics = 4;

    Sector* sector_;
    int high_;
    int low_;
    int tics_ = kTics;
};

} // namespace

void spawnFlash(Level& level, Sector& sector) {
    sector.special = 0;
    level.thinkers.add(std::make_unique<Flash>(sector, (level.random.next() & 64) + 1));
}

void spawnStrobe(Level& level, Sector& sector, int darkTics, StrobeStart start) {
    sector.special = 0;
    const int tics = start == StrobeStart::Together ? 1 : (level.random.next() & 7) + 1;
    level.thinkers.add(std::make_unique<Strobe>(sector, darkTics, tics));
}

void spawnGlow(Level& level, Sector& sector) {
    sector.special = 0;
    level.thinkers.add(std::make_unique<Glow>(sector));
}

void spawnFireFlicker(Level& level, Sector& sector) {
    sector.special = 0;
    level.thinkers.add(std::make_unique<FireFlicker>(sector));
}

} // namespace doom::play
