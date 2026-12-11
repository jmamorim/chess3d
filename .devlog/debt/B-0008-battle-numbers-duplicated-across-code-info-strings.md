---
id: B-0008
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
---
# Battle numbers duplicated across code, info strings and docs

## Shortcut
Skill multipliers, chances and cooldowns are literals in act() switch cases. Parallel one-line description strings are in kStats, and the full tables are re-typed in docs/battle-mode.md.

Evidence: src/battle/battle.cpp:10-24,306-373; docs/battle-mode.md:5-26

## Why
Retuning one value needs edits in three places and the strings can drift (kStats text already differs from the docs wording).

## Payoff plan
Drive skills from a data table that also generates the UI text; check docs against it in a test.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
