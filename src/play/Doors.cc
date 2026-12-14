// Ported from linuxdoom-1.10/p_doors.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Doors.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

#include "math/Fixed.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapObject.h"
#include "play/MovingPlane.h"
#include "play/Player.h"
#include "play/Specials.h"
#include "play/Thinker.h"

namespace doom::play {

using math::Fixed;

namespace {

constexpr int kTicsPerSecond = 35;

enum class DoorState : std::uint8_t { Opening, WaitingOpen, Closing, WaitingClosed };

// vldoor_t and T_VerticalDoor
class Door : public Thinker {
public:
    Door(Sector& sector, DoorKind kind, DoorSpeed speed)
        : sector_(&sector), speed_(Fixed::fromInt(speed == DoorSpeed::Fast ? 8 : 2)), kind_(kind) {
        constexpr Fixed kUnderCeiling = Fixed::fromInt(4);

        top_ = lowestCeilingAround(sector) - kUnderCeiling;
    }

    // It does not move until then
    void wait(DoorState state, int tics) {
        state_ = state;
        tics_ = tics;
    }

    void setTop(Fixed top) { top_ = top; }

    bool isClosing() const { return state_ == DoorState::Closing; }
    void open() { state_ = DoorState::Opening; }
    void close() { state_ = DoorState::Closing; }

    void think(Level& level) override {
        switch (state_) {
        case DoorState::WaitingOpen:
            if (--tics_ == 0) {
                close();
            }
            break;
        case DoorState::WaitingClosed:
            if (--tics_ == 0) {
                open();

                if (kind_ == DoorKind::Delayed) {
                    kind_ = DoorKind::Raise;
                }
            }
            break;
        case DoorState::Opening:
            if (raiseCeiling(level.map, *sector_, speed_, top_) == PlaneMove::Arrived) {
                arriveOpen();
            }
            break;
        case DoorState::Closing:
            switch (lowerCeiling(level.map, *sector_, speed_, sector_->floorHeight)) {
            case PlaneMove::Arrived:
                arriveClosed();
                break;
            case PlaneMove::Blocked:
                // There is someone under it. The ones that only close insist
                if (kind_ != DoorKind::Close) {
                    open();
                }
                break;
            case PlaneMove::Moving:
                break;
            }
            break;
        }
    }

private:
    // A door can be used while it moves, so it may arrive where its kind does not expect. Then it goes on pushing
    // forever, like in the original
    void arriveOpen() {
        constexpr int kOpenTics = 150; // VDOORWAIT: a bit more than 4 seconds

        if (kind_ == DoorKind::Raise) {
            wait(DoorState::WaitingOpen, kOpenTics);
        } else if (kind_ == DoorKind::Open || kind_ == DoorKind::CloseThenOpen) {
            finish();
        }
    }

    void arriveClosed() {
        if (kind_ == DoorKind::CloseThenOpen) {
            wait(DoorState::WaitingClosed, 30 * kTicsPerSecond);
        } else if (kind_ == DoorKind::Raise || kind_ == DoorKind::Close) {
            finish();
        }
    }

    void finish() {
        sector_->mover = nullptr;
        remove();
    }

    Sector* sector_;
    Fixed top_;
    Fixed speed_;
    int tics_ = 0; // until it stops waiting
    DoorKind kind_;
    DoorState state_ = DoorState::Opening;
};

Door& addDoor(Level& level, Sector& sector, DoorKind kind, DoorSpeed speed) {
    auto door = std::make_unique<Door>(sector, kind, speed);
    Door& added = *door;
    level.thinkers.add(std::move(door));
    sector.mover = &added;

    return added;
}

// What a line that opens a door does
struct DoorLine {
    DoorKind kind = DoorKind::Raise;
    DoorSpeed speed = DoorSpeed::Normal;
    std::optional<KeyColor> key = std::nullopt; // the one it needs
};

DoorLine doorLineOf(int special) {
    switch (special) {
    case 26:
        return {.key = KeyColor::Blue};
    case 27:
        return {.key = KeyColor::Yellow};
    case 28:
        return {.key = KeyColor::Red};
    case 31:
        return {.kind = DoorKind::Open};
    case 32:
        return {.kind = DoorKind::Open, .key = KeyColor::Blue};
    case 33:
        return {.kind = DoorKind::Open, .key = KeyColor::Red};
    case 34:
        return {.kind = DoorKind::Open, .key = KeyColor::Yellow};
    case 117:
        return {.speed = DoorSpeed::Fast};
    case 118:
        return {.kind = DoorKind::Open, .speed = DoorSpeed::Fast};
    default: // 1
        return {};
    }
}

// The original also says which key is missing
bool hasKey(const MapObject& user, KeyColor color) {
    return user.player != nullptr && user.player->hasKey(color);
}

} // namespace

bool moveDoors(Level& level, const Line& line, DoorKind kind, DoorSpeed speed) {
    bool hasMoved = false;

    for (Sector& sector : level.map.sectors) {
        if (sector.tag != line.tag || sector.mover != nullptr) {
            continue;
        }

        Door& door = addDoor(level, sector, kind, speed);
        hasMoved = true;

        if (kind == DoorKind::Close || kind == DoorKind::CloseThenOpen) {
            door.close();
        }

        // It goes back to where it was
        if (kind == DoorKind::CloseThenOpen) {
            door.setTop(sector.ceilingHeight);
        }
    }

    return hasMoved;
}

bool openLockedDoors(Level& level, const Line& line, const MapObject& user) {
    KeyColor color = KeyColor::Blue; // 99 and 133

    if (line.special == 134 || line.special == 135) {
        color = KeyColor::Red;
    } else if (line.special == 136 || line.special == 137) {
        color = KeyColor::Yellow;
    }

    return hasKey(user, color) && moveDoors(level, line, DoorKind::Open, DoorSpeed::Fast);
}

void useDoor(Level& level, Line& line, const MapObject& user) {
    const DoorLine doorLine = doorLineOf(line.special);

    // The original also says which key is missing
    if (doorLine.key && !hasKey(user, *doorLine.key)) {
        return;
    }

    // The original does not check it
    if (line.back == nullptr) {
        return;
    }

    Sector& sector = *line.back->sector;

    if (sector.mover != nullptr && doorLine.kind == DoorKind::Raise) {
        // The original does not check if what moves is a door
        if (auto* door = dynamic_cast<Door*>(sector.mover)) {
            if (door->isClosing()) {
                door->open();
            } else if (user.player != nullptr) { // the monsters never close doors
                door->close();
            }
        }

        return;
    }

    addDoor(level, sector, doorLine.kind, doorLine.speed);

    if (doorLine.kind == DoorKind::Open) {
        line.special = 0; // only once
    }
}

void closeLater(Level& level, Sector& sector) {
    Door& door = addDoor(level, sector, DoorKind::Raise, DoorSpeed::Normal);
    door.wait(DoorState::WaitingOpen, 30 * kTicsPerSecond);
    // If there is someone under it, it goes back here. The original forgets to say where
    door.setTop(sector.ceilingHeight);
    sector.special = 0;
}

void openLater(Level& level, Sector& sector) {
    addDoor(level, sector, DoorKind::Delayed, DoorSpeed::Normal)
        .wait(DoorState::WaitingClosed, 5 * 60 * kTicsPerSecond);
    sector.special = 0;
}

} // namespace doom::play
