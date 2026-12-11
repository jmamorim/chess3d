---
id: D-0004
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [core]
chosen: 1
---
# Rules core has no raylib dependency, so tests run headless

## Context
The rules, AI, battle and game logic need testing without a window.

Evidence: CMakeLists.txt:21-22,49-60

## Options
1. **Static lib `chess` with no raylib, linked by test executables and the app**
2. **Tests inside the app binary** — needs a GL context

## Decision
Static lib `chess` with no raylib, linked by test executables and the app. The CMake comment says the rules and battle mode have no raylib dependency so they can be tested headless (CMakeLists.txt:21). Tests are only registered when not Emscripten (:50).

## Consequences
Roguelike run logic in `src/rogue/run.cpp` was added to this lib too (CMakeLists.txt:22).

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
