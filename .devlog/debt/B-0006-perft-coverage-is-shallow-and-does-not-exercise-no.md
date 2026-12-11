---
id: B-0006
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [core]
---
# Perft coverage is shallow and does not exercise noCheck

## Shortcut
Depths are 3-4 (start position depth 4 only). There are no deeper runs and no perft for noCheck or earlyPromo. Castling and ep correctness are asserted only through those node counts.

Evidence: tests/perft.cpp:23-27; tests/rules.cpp:78-89

## Why
Subtle move-gen bugs at higher depth would slip through.

## Payoff plan
Add depth 5 as a slow test and a few noCheck cases with hand-computed counts.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
