---
id: B-0005
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [core]
---
# Docs and README lag the code: roguelike mode is missing from the README, and tests are described inconsistently

## Shortcut
The README never mentions the roguelike mode or tests/roguelike.cpp, and the ctest comment omits it. Commit 547ba90 says '(in development)', while docs/roguelike.md:3 says implemented, with numbers 'to tune'. game.hpp's header comment says 'chess and battle mode' but the class owns the rogue state. perft.cpp keeps its own failure counter instead of check.hpp.

Evidence: README.md:10,70-86; CMakeLists.txt:57-60; docs/roguelike.md:3; src/game/game.hpp:2; tests/perft.cpp:23

## Why
Newcomers get a wrong map, and the status of roguelike mode is unclear.

## Payoff plan
Add a Roguelike section and test line to the README, update the game.hpp comment, and switch perft to check.hpp.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
