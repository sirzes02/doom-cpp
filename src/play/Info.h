// Ported from linuxdoom-1.10/info.h and p_mobj.h
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "math/Fixed.h"
#include "play/InfoIds.h"
#include "sound/SoundIds.h"

namespace doom::play {

// A step of an animation (state_t): what is seen, for how long, and what comes next. A monster that walks, shoots or
// dies goes from state to state.
struct State {
    static constexpr int kForever = -1;

    std::string_view sprite; // 4 letters
    int frame = 0;           // 0 is A
    bool isBright = false;   // it is seen with all the light, like a lamp (FF_FULLBRIGHT)
    int tics = 0;
    Action action = Action::None; // what it does when it comes into the state
    StateId next = StateId::Null; // after Null, the thing disappears
};

// What a thing is like or what is happening to it (mobjflag_t). Each one is a bit, to have several in a number.
namespace flags {

inline constexpr std::uint32_t kSpecial = 0x1; // it can be picked up
inline constexpr std::uint32_t kSolid = 0x2;
inline constexpr std::uint32_t kShootable = 0x4;
inline constexpr std::uint32_t kNoSector = 0x8;    // it is in no list of its sector, so it is not seen
inline constexpr std::uint32_t kNoBlockMap = 0x10; // nor in the block map, so nothing can bump into it
inline constexpr std::uint32_t kAmbush = 0x20;     // a deaf monster: it waits until it sees the player
inline constexpr std::uint32_t kJustHit = 0x40;
inline constexpr std::uint32_t kJustAttacked = 0x80;
inline constexpr std::uint32_t kSpawnCeiling = 0x100; // it hangs from the ceiling
inline constexpr std::uint32_t kNoGravity = 0x200;
inline constexpr std::uint32_t kDropOff = 0x400; // it can jump off high places
inline constexpr std::uint32_t kPickUp = 0x800;  // it picks things up
inline constexpr std::uint32_t kNoClip = 0x1000; // it goes through walls
inline constexpr std::uint32_t kSlide = 0x2000;  // it slides along walls
inline constexpr std::uint32_t kFloat = 0x4000;  // it flies
inline constexpr std::uint32_t kTeleport = 0x8000;
inline constexpr std::uint32_t kMissile = 0x10000;
inline constexpr std::uint32_t kDropped = 0x20000; // a dead monster left it
inline constexpr std::uint32_t kShadow = 0x40000;  // it is blurred, like a spectre
inline constexpr std::uint32_t kNoBlood = 0x80000; // it does not bleed, like a barrel
inline constexpr std::uint32_t kCorpse = 0x100000;
inline constexpr std::uint32_t kInFloat = 0x200000;
inline constexpr std::uint32_t kCountKill = 0x400000; // it counts for the kills at the end of the level
inline constexpr std::uint32_t kCountItem = 0x800000; // and for the items
inline constexpr std::uint32_t kSkullFly = 0x1000000; // a lost soul that attacks
inline constexpr std::uint32_t kNotInDeathmatch = 0x2000000;

} // namespace flags

// What all the things of a kind have in common (mobjinfo_t).
struct ObjectInfo {
    int mapNumber = -1; // its number in the maps, or -1 if they cannot have it
    StateId spawnState = StateId::Null;
    int health = 0;
    StateId seeState = StateId::Null; // when it sees the player
    sound::Sound seeSound = sound::Sound::None;
    int reactionTime = 0;
    sound::Sound attackSound = sound::Sound::None;
    StateId painState = StateId::Null;
    int painChance = 0; // of 256
    sound::Sound painSound = sound::Sound::None;
    StateId meleeState = StateId::Null;   // when it attacks from near
    StateId missileState = StateId::Null; // and from far
    StateId deathState = StateId::Null;
    StateId gibState = StateId::Null; // when it dies in pieces (xdeathstate)
    sound::Sound deathSound = sound::Sound::None;
    int speed = 0; // in units of the map for the monsters, and in the raw units of Fixed for what they shoot
    math::Fixed radius;
    math::Fixed height;
    int mass = 0;
    int damage = 0;
    sound::Sound activeSound = sound::Sound::None;
    std::uint32_t flags = 0;
    StateId raiseState = StateId::Null; // when an arch-vile brings it back to life
};

const State& stateOf(StateId id);
const ObjectInfo& infoOf(ObjectKind kind);

// The kind of thing with a number in the maps, if there is one.
std::optional<ObjectKind> kindOf(int mapNumber);

} // namespace doom::play
