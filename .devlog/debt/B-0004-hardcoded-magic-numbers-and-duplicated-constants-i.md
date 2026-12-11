---
id: B-0004
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [core]
---
# Hardcoded magic numbers and duplicated constants in the evaluation

## Shortcut
The material values appear twice: `kValue` (ai.cpp:83) and the literal `2*320+2*330+2*500+900` (ai.cpp:212). `kMaxPly` is 60 with killers sized [64]. A rogue king is 400. The per-level limits are literals in app.hpp.

Evidence: src/ai/ai.cpp:82-83,167,212; src/app/app.hpp:31

## Why
Changing a piece value silently skews the phase blend.

## Payoff plan
Derive `full` from kValue and name the level constants.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
