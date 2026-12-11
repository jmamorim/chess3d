---
id: B-0003
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [core]
---
# Weak AI position hashing: FNV over the board, with a linear repetition scan, and no transposition table

## Shortcut
`hashOf` hashes the raw board bytes with FNV-1a and ignores noCheck/earlyPromo. `repeated()` scans the whole path linearly. A single prior occurrence scores as a draw. Quiescence does not handle check evasions.

Evidence: src/ai/ai.cpp:181-189,390-395,339-349

## Why
This caps search strength and speed, which matters most in the browser, where Hard gets less depth (README.md:50).

## Payoff plan
Add Zobrist keys incrementally plus a TT, and extend quiescence for in-check nodes.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
