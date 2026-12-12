# 0002. One folder per subsystem, not per prefix

- Status: Accepted
- Date: 2026-12-11

## Context

The original keeps every file in one folder and marks its subsystem with a prefix: `r_` for the renderer, `p_` for the
play simulation, `i_` for the system interface.

## Decision

We will turn each prefix into a folder and a namespace: `r_bsp.c` becomes `src/render/Bsp.cc` in `doom::render`. `m_`
is a mix, so its files go where they are used. The roadmap lists where every original file goes.

`z_zone.c`, the memory allocator, will not be ported: containers and `std::unique_ptr` replace it. It is still read as
a lesson, since its tags explain how long the game keeps each piece of data.

## Consequences

- Finding the original of a file takes the roadmap or the comment at its top.
- Include paths show dependencies between subsystems, so wrong ones are easy to notice.
