# DOOM C++ port — Guidelines for coding agents

## How we work

- This is a study project: the developer types the code. Give code and commands in the chat and explain them; do not write or edit files under `src/`, `test/` or `main.cc` unless explicitly asked. Configuration and docs follow the same rule.
- Explain in Spanish. Code, comments, docs and commits are in English.
- One lesson per file or small group of files, in the order of `docs/ROADMAP.md`: show the relevant original code, explain what it does and why it was written that way, give the C++ version, then its tests. Leave room for questions before the next lesson.
- Check lesson code before giving it: build it, test it and run clang-tidy on a copy outside the project.
- Read-only inspection, builds and tests need no approval. Staging, committing and pushing do.
- When a lesson is done, propose marking it in `docs/ROADMAP.md`.

## The port

- The original is in `reference/DOOM/linuxdoom-1.10/` (not versioned; `scripts/setup.sh` downloads it). Read it, never edit it, never `#include` it.
- Keep the game's behavior, modernize its form (docs/adr/0001): same integer arithmetic, same table values, same order of random numbers. Comparing with the original beats rewriting from memory.
- Every ported file starts with where it comes from, the original copyright and the license:

  ```cpp
  // Ported from linuxdoom-1.10/m_fixed.h and m_fixed.c
  // Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
  ```

- A deliberate difference from the original gets a comment saying what and why.
- The folder and the new name of each original file are in `docs/ROADMAP.md`.
- WAD files are copyrighted: never commit them or put their contents in tests. Tests build small WADs in memory.

## C++ style

- `.clang-format` is the source of truth: 4 spaces, 120 columns. Code compiles without warnings with `DOOM_WARNING_FLAGS` (`CMakeLists.txt`). Fix warnings with the right types and explicit `static_cast`s; never with pragmas or by removing flags.
- PascalCase for types, camelCase for functions and variables, a trailing `_` for private members, `kName` for constants.
- `#pragma once` in headers. No `using namespace` in headers. Files are `.h` / `.cc`, named after their main type or topic.
- Code lives in `namespace doom::<folder>`.
- `constexpr` and `enum class` instead of `#define`; `std::array`, `std::span` and `std::string_view` instead of raw pointers with a size; no raw `new`/`delete`, `malloc` or `goto`.
- Fixed-size integers (`std::int16_t`, ...) for data read from a WAD and for arithmetic that depends on the size.
- No new global state: the original's globals become members or parameters.
- Only `src/platform/` includes SDL.

## Testing

- Catch2 in `test/`, mirroring `src/` (`src/math/Fixed.h` → `test/math/FixedTest.cc`), tagged with the folder (`[math]`).
- `src/platform/` is checked by running the game and is left out of coverage.

## Build workflow

- New clone: `./scripts/setup.sh`. A new tool goes in the `Brewfile`, which CI installs too.
- Presets: `dev`, `sanitize`, `coverage`, `release`, each in `build/<preset>/`. `cmake --preset dev` · `cmake --build --preset dev` · `ctest --preset dev`.
- Format: `./scripts/format.sh` · Static analysis: `./scripts/tidy.sh` · Coverage: `./scripts/coverage.sh`.
- A clang-tidy check is disabled only in `.clang-tidy`, with its reason; a single line only with `// NOLINTNEXTLINE(check-name): reason`.
- CI (`.github/workflows/tests.yml`): `lint`, `sanitize` and `coverage`, with warnings as errors.
- Decisions that shape the project are in `docs/adr/`. A new one gets a new ADR; accepted ones are superseded, not rewritten.
