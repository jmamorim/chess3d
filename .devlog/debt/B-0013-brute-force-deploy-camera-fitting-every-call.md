---
id: B-0013
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
---
# Brute-force deploy camera fitting every call

## Shortcut
`deployCamera` scans up to about 50 distances times 41 target offsets with `GetWorldToScreen` projections. It is called from both `updateDeploy` and `drawDeploy`, and it calls `deployHits` itself.

Evidence: src/rogue/rogue_screens.cpp:356-389,397,486

## Why
This is repeated per-frame work whose result only depends on window size and relic count.

## Payoff plan
Cache the camera keyed on screen size and header height, or solve it analytically.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
