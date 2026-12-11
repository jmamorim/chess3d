---
id: Q-0001
type: question
status: answered
date: 2026-12-07T10:15
branch: main
tags: [core]
chosen: 2
---
# Is the Elo benchmark reproducible?

## Context
README.md:44-50 states Elo per level, measured over 200 games against Stockfish with UCI_LimitStrength. No harness, script or UCI adapter exists in the repo (git ls-files shows none, and grep for 'stockfish' hits only the README). Whether the numbers are re-measured after AI changes is unknown.

## Options
1. **Commit the match harness under tools/**
2. **Mark the numbers as a one-off measurement**

## Answer
Mark the numbers as a one-off measurement.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: the code and docs leave this undecided.
- 2026-12-11 16:01 · Answered with option 2.
- 2026-12-11 16:05 · Done in L-0018: README marks the Elo numbers as a one-off measurement.
