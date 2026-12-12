// Ported from linuxdoom-1.10/m_argv.h and m_argv.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace doom::app {

// The command line, such as `doom -skill 4 -nomonsters`. Names match in upper or lower case.
class Arguments {
public:
    // Takes argv whole: its first element is the program's name and never matches.
    explicit Arguments(std::span<const char* const> argv);

    // True if the argument is there (M_CheckParm).
    bool has(std::string_view name) const;

    // The argument that follows `name`: "4" for "-skill". Empty if `name` is missing or is the last one.
    std::optional<std::string_view> valueAfter(std::string_view name) const;

private:
    std::optional<std::size_t> find(std::string_view name) const;

    std::vector<std::string> arguments_;
};

} // namespace doom::app
