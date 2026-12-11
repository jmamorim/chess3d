---
id: D-0013
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
commits: [547ba90]
links: [L-0014]
chosen: 1
---
# Keep run rules free of raylib and the battle game

## Context
The run needs gold, shop, items, relics and waves on top of battle mode, and the repo already tests chess and battle code headless.

Evidence: src/rogue/run.hpp:2; CMakeLists.txt:20-21

## Options
1. **Pure-data `rogue::Run` in the `chess` lib, with `App` screens separate** — testable without a window, but needs glue functions like `stagePosition` and `applyStageResult`
2. **Put run state inside `App`** — less glue, but untestable headless

## Decision
Pure-data `rogue::Run` in the `chess` lib, with `App` screens separate. The header says 'Pure data: no rendering, no battle hookup', and run.cpp is compiled into the `chess` static lib. The CMake comment says the chess and battle code has no raylib dependency so it can be tested headless.

## Consequences
Rules are covered by `tests/roguelike.cpp`. All UI logic sits in untested App members.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
