// Ported from linuxdoom-1.10/m_argv.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#include "app/Arguments.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

namespace doom::app {

namespace {

// strcasecmp, which is not part of standard C++
bool equalIgnoreCase(std::string_view a, std::string_view b) {
    return std::ranges::equal(a, b,
                              [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
}

} // namespace

Arguments::Arguments(std::span<const char* const> argv) : arguments_(argv.begin(), argv.end()) {}

bool Arguments::has(std::string_view name) const {
    return find(name).has_value();
}

std::optional<std::string_view> Arguments::valueAfter(std::string_view name) const {
    const auto index = find(name);

    if (!index || *index + 1 >= arguments_.size()) {
        return std::nullopt;
    }

    return arguments_[*index + 1];
}

std::optional<std::size_t> Arguments::find(std::string_view name) const {
    for (std::size_t i = 1; i < arguments_.size(); ++i) {
        if (equalIgnoreCase(arguments_[i], name)) {
            return i;
        }
    }

    return std::nullopt;
}

} // namespace doom::app
