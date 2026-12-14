#include "play/Info.h"

#include <catch2/catch_test_macros.hpp>

#include "math/Fixed.h"
#include "play/InfoIds.h"
#include "sound/SoundIds.h"

using doom::math::Fixed;
using doom::play::Action;
using doom::play::infoOf;
using doom::play::kindOf;
using doom::play::ObjectKind;
using doom::play::State;
using doom::play::StateId;
using doom::play::stateOf;
using doom::sound::Sound;

TEST_CASE("stateOf gives the steps of an animation", "[play]") {
    const State& imp = stateOf(StateId::TrooStnd);
    CHECK(imp.sprite == "TROO");
    CHECK(imp.frame == 0);
    CHECK(imp.tics == 10);
    CHECK(imp.action == Action::Look);
    CHECK(imp.next == StateId::TrooStnd2);
    CHECK_FALSE(imp.isBright);

    const State& lamp = stateOf(StateId::Colu);
    CHECK(lamp.frame == 0);
    CHECK(lamp.isBright);
    CHECK(lamp.tics == State::kForever);

    // The last one of the table
    CHECK(stateOf(StateId::Tech2lamp4).sprite == "TLP2");
    CHECK(stateOf(StateId::Tech2lamp4).next == StateId::Tech2lamp);
}

TEST_CASE("infoOf says what a kind of thing is like", "[play]") {
    namespace flags = doom::play::flags;
    const auto& zombie = infoOf(ObjectKind::Possessed);
    CHECK(zombie.mapNumber == 3004);
    CHECK(zombie.health == 20);
    CHECK(zombie.radius == Fixed::fromInt(20));
    CHECK(zombie.height == Fixed::fromInt(56));
    CHECK(zombie.seeSound == Sound::Posit1);
    CHECK(zombie.meleeState == StateId::Null);
    CHECK(zombie.deathState == StateId::PossDie1);
    CHECK(zombie.flags == (flags::kSolid | flags::kShootable | flags::kCountKill));
    CHECK(infoOf(ObjectKind::Rocket).speed == Fixed::fromInt(20).raw());
}

TEST_CASE("kindOf finds a thing by its number in the maps", "[play]") {
    CHECK(kindOf(3001) == ObjectKind::Troop);
    CHECK(kindOf(2035) == ObjectKind::Barrel);
    CHECK_FALSE(kindOf(9999).has_value());
    CHECK_FALSE(kindOf(-1).has_value()); // what the kinds that are not in the maps have
}
