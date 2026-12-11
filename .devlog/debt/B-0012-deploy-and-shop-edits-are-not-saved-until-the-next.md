---
id: B-0012
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
---
# Deploy and shop edits are not saved until the next transition

## Shortcut
`saveRun` is called only at run start, at Shop Continue and at stage clear. Placements, item attaches and sells during deploy, and shop purchases before Continue, are not persisted.

Evidence: src/rogue/rogue_screens.cpp:122-130,229-237,656; docs/roguelike.md:119

## Why
Quitting mid-deploy loses the player's arrangement. The docs only say a mid-stage quit restarts from the deploy screen.

## Payoff plan
Save on each mutating click, or on leaving the screen via Esc or R. The wave stays stable because it is derived from the rng state.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
- 2026-12-11 16:05 · Q-0009 chose to keep transition-only saves, so this is now an accepted behaviour, not unplanned debt.
