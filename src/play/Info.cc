// Ported from linuxdoom-1.10/info.c and p_mobj.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "play/Info.h"

#include <algorithm>
#include <cstddef>
#include <optional>

#include "play/InfoData.h"
#include "play/InfoIds.h"

namespace doom::play {

const State& stateOf(StateId id) {
    return kStates[static_cast<std::size_t>(id)];
}

const ObjectInfo& infoOf(ObjectKind kind) {
    return kKinds[static_cast<std::size_t>(kind)];
}

std::optional<ObjectKind> kindOf(int mapNumber) {
    const auto* const found = std::ranges::find(kKinds, mapNumber, &ObjectInfo::mapNumber);

    if (mapNumber < 0 || found == kKinds.end()) {
        return std::nullopt;
    }

    return static_cast<ObjectKind>(found - kKinds.begin());
}

} // namespace doom::play
