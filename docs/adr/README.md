# Architecture decision records

Each file records one decision that shapes the project: the problem, what was decided, and what it costs.

| ADR                                  | Decision                                  | Status   |
| ------------------------------------ | ----------------------------------------- | -------- |
| [0001](0001-faithful-port.md)        | Same behavior, modern C++                 | Accepted |
| [0002](0002-folders-by-subsystem.md) | One folder per subsystem, not per prefix  | Accepted |

To add one, copy [`template.md`](template.md) to `NNNN-short-title.md`, keep it to one screen and add it to the table.
ADRs are not edited to change a decision: write a new one and mark the old one as superseded.
