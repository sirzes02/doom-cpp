// Ported from linuxdoom-1.10/p_switch.c and p_spec.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Switches.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "play/Doors.h"
#include "play/Level.h"
#include "play/Map.h"
#include "play/MapObject.h"

namespace doom::play {

namespace {

// Each switch has two textures, SW1 and SW2 with one of these names (alphSwitchList). The original only looks for the
// ones of the game that is being played, but the others are not in its maps
constexpr std::array<std::string_view, 40> kSwitchNames = {
    // Doom, the first episode
    "BRCOM", "BRN1", "BRN2", "BRNGN", "BROWN", "COMM", "COMP", "DIRT", "EXIT", "GRAY", "GRAY1", "METAL", "PIPE", "SLAD",
    "STARG", "STON1", "STON2", "STONE", "STRTN",
    // Doom, the other episodes
    "BLUE", "CMT", "GARG", "GSTON", "HOT", "LION", "SATYR", "SKIN", "VINE", "WOOD",
    // Doom II
    "PANEL", "ROCK", "MET2", "WDMET", "BRIK", "MOD1", "ZIM", "STON6", "TEK", "MARB", "SKULL"};

constexpr std::string_view kOff = "SW1";
constexpr std::string_view kOn = "SW2";

enum class Uses : std::uint8_t { Once, Many };

// Changes the texture of a switch for its other one (P_ChangeSwitchTexture). The original also makes a sound
void press(Level& level, Line& line, Uses uses) {
    constexpr int kButtonTics = 35; // BUTTONTIME: one second
    constexpr std::array kPlaces = {&Side::topTexture, &Side::middleTexture, &Side::bottomTexture};

    if (uses == Uses::Once) {
        line.special = 0;
    }

    for (const std::string_view name : kSwitchNames) {
        for (const std::string_view start : {kOff, kOn}) {
            for (const auto place : kPlaces) {
                std::string& texture = line.front->*place;

                if (!texture.starts_with(start) || std::string_view(texture).substr(start.size()) != name) {
                    continue;
                }

                // If it was already pressed, it will go back when it had to
                if (uses == Uses::Many &&
                    std::ranges::find(level.buttons, &line, &Button::line) == level.buttons.end()) {
                    level.buttons.push_back({.line = &line, .place = place, .texture = texture, .tics = kButtonTics});
                }

                texture.replace(0, start.size(), start == kOff ? kOn : kOff);

                return;
            }
        }
    }
}

} // namespace

void useLine(Level& level, Line& line, const MapObject& user) {
    // If it has done something, the switch moves
    const auto doors = [&](DoorKind kind, DoorSpeed speed, Uses uses) {
        if (moveDoors(level, line, kind, speed)) {
            press(level, line, uses);
        }
    };
    const auto lockedDoors = [&](Uses uses) {
        if (openLockedDoors(level, line, user)) {
            press(level, line, uses);
        }
    };

    switch (line.special) {
    // A door that is there
    case 1:
    case 26:
    case 27:
    case 28:
    case 31:
    case 32:
    case 33:
    case 34:
    case 117:
    case 118:
        useDoor(level, line, user);
        break;
    // Switches that work once
    case 29:
        doors(DoorKind::Raise, DoorSpeed::Normal, Uses::Once);
        break;
    case 50:
        doors(DoorKind::Close, DoorSpeed::Normal, Uses::Once);
        break;
    case 103:
        doors(DoorKind::Open, DoorSpeed::Normal, Uses::Once);
        break;
    case 111:
        doors(DoorKind::Raise, DoorSpeed::Fast, Uses::Once);
        break;
    case 112:
        doors(DoorKind::Open, DoorSpeed::Fast, Uses::Once);
        break;
    case 113:
        doors(DoorKind::Close, DoorSpeed::Fast, Uses::Once);
        break;
    case 133:
    case 135:
    case 137:
        lockedDoors(Uses::Once);
        break;
    // Buttons: they can be pressed again
    case 42:
        doors(DoorKind::Close, DoorSpeed::Normal, Uses::Many);
        break;
    case 61:
        doors(DoorKind::Open, DoorSpeed::Normal, Uses::Many);
        break;
    case 63:
        doors(DoorKind::Raise, DoorSpeed::Normal, Uses::Many);
        break;
    case 114:
        doors(DoorKind::Raise, DoorSpeed::Fast, Uses::Many);
        break;
    case 115:
        doors(DoorKind::Open, DoorSpeed::Fast, Uses::Many);
        break;
    case 116:
        doors(DoorKind::Close, DoorSpeed::Fast, Uses::Many);
        break;
    case 99:
    case 134:
    case 136:
        lockedDoors(Uses::Many);
        break;
    default:
        break;
    }
}

void updateButtons(Level& level) {
    for (Button& button : level.buttons) {
        --button.tics;

        if (button.tics == 0) {
            button.line->front->*button.place = button.texture;
        }
    }

    std::erase_if(level.buttons, [](const Button& button) { return button.tics == 0; });
}

} // namespace doom::play
