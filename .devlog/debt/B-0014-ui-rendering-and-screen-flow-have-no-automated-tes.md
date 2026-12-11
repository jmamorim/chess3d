---
id: B-0014
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
---
# UI, rendering and screen flow have no automated tests

## Shortcut
The only roguelike test is `tests/roguelike.cpp`, which links just the `chess` lib. `rogue_screens.cpp`, `app.cpp`, `hud.cpp` and `src/render/*` are only built into the `chess3d` executable.

Evidence: CMakeLists.txt:24-28,60-63; grep of tests/ finds no screen or deployCamera references

## Why
Resolve, save and summary transitions are guarded only by manual play. The commit message already notes an interface bug (a sell button) fixed by hand.

## Payoff plan
Move `resolveStage` and `endRun` logic into the rogue lib as pure functions, then test them.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
