# 0001. Same behavior, modern C++

- Status: Accepted
- Date: 2026-12-11

## Context

The goal is to study DOOM by porting linuxdoom 1.10 from C to C++. It could be compiled as C++ with few changes, which
teaches little C++, or redesigned freely, which stops being DOOM.

## Decision

We will rewrite it file by file in C++20, keeping what the game computes (fixed-point arithmetic, lookup tables, the
random number table and the order it is read in) and modernizing how it is written (types, ownership, no globals).
The original source is downloaded to `reference/`, not versioned. Windowing, input and sound, which were X11 and
Linux-specific, will use SDL3.

## Consequences

- Each piece can be compared with the original, number by number.
- Little can be seen on screen until the WAD reader and the video code are ported; tests show progress before that.
- The port derives from GPL v2 code, so it is GPL v2 too.
- The original relies on behavior that C++ leaves undefined, such as signed overflow. The sanitizers find it; each case
  is made explicit and commented.
