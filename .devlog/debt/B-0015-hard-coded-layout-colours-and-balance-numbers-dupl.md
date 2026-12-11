---
id: B-0015
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
---
# Hard-coded layout, colours and balance numbers duplicated in code and docs

## Shortcut
The item, relic and piece tables exist twice: in `kItems`, `kRelics` and `kPieces`, and in hand-written docs tables. Balance numbers are inline (4+(stage-1)/2 deploy cap, 5+stage/2 reward, wave 3+2n). The doc itself says 'numbers are starting values to tune after playtesting'. Backdrop colour {22,22,28} appears in app.cpp:405 and as `kBackdrop`. `16 - left` is hard-coded in hud.cpp:126.

Evidence: src/rogue/run.cpp:13-70; docs/roguelike.md:5,41-109; src/app/app.cpp:405; src/rogue/rogue_screens.cpp:26

## Why
The docs can drift from the code, and no test checks that they agree (inferred). Retuning means editing several places.

## Payoff plan
Generate the docs tables from the code tables, or test against them. Hoist the constants into a tuning struct.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
