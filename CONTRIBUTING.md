# Contributing

The coding rules are in [AGENTS.md](AGENTS.md) (they apply to people too) and the design decisions in
[docs/adr/](docs/adr/README.md).

## Setting up

`./scripts/setup.sh` installs the missing tools, downloads the original source, turns on the git hooks, builds and
runs the tests. It is safe to run again.

VS Code suggests its extensions when you open the folder: **clangd** (completion and live clang-tidy warnings; keep the
Microsoft C/C++ engine disabled), **CodeLLDB** (`F5` debugs the game or the tests), **CMake Tools** and
**EditorConfig**. `Cmd+Shift+B` builds.

## Porting a file

1. Read the original in `reference/DOOM/linuxdoom-1.10/`.
2. Write the C++ version in the folder [docs/ROADMAP.md](docs/ROADMAP.md) gives, and its test in `test/`.
3. Build and test:

   ```sh
   cmake --build --preset dev && ctest --preset dev
   ```

4. Mark it in the roadmap and commit.

## Before you push

CI runs the same checks:

```sh
./scripts/format.sh --check                                                                # the pre-commit hook formats staged files
./scripts/tidy.sh                                                                          # static analysis
cmake --preset sanitize && cmake --build --preset sanitize && ctest --preset sanitize      # memory errors, undefined behavior
./scripts/coverage.sh                                                                      # fails below its minimum
```

## Commits

The commit-msg hook checks the Conventional Commits format, `type(scope): short description`, with the types `feat`,
`fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore` and `revert`. For example:
`feat(math): port fixed-point arithmetic`.
