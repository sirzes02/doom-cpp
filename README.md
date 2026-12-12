# DOOM in C++

A port of id Software's [DOOM source code](https://github.com/id-Software/DOOM) (linuxdoom 1.10, C) to modern C++20,
written file by file to study how the game works.

What is done and what comes next: [docs/ROADMAP.md](docs/ROADMAP.md).

## Getting started

Needs macOS with the Xcode command line tools and [Homebrew](https://brew.sh).

```sh
./scripts/setup.sh    # tools, original source, git hooks, build and tests
./build/dev/doom
```

## Layout

| Folder           | What it holds                                                  |
| ---------------- | -------------------------------------------------------------- |
| `src/`           | The port, one folder per subsystem                             |
| `test/`          | Catch2 tests, mirroring `src/`                                 |
| `reference/DOOM` | The original C source, to read (not versioned)                 |
| `wads/`          | Your own game data, such as `doom1.wad` (not versioned)        |
| `docs/`          | Roadmap and design decisions ([docs/adr/](docs/adr/README.md)) |

How to work on it: [CONTRIBUTING.md](CONTRIBUTING.md).

## License

GNU GPL v2, like the original source ([LICENSE](LICENSE)). DOOM is copyright (C) 1993-1996 id Software, Inc. The game
data (WAD files) is not covered by it and is not included.
