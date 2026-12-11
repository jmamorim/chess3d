---
id: B-0016
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
---
# Stale or inconsistent status markers

## Shortcut
docs/roguelike.md is headed '(design draft)' but states 'Status: implemented'. The commit message says 'roguelike mode(in development)'. The enum value `Hit::MainMenu` is declared but never used. `stageGold_` is stored as App state only to feed the end screen. Scholar's Tome and Tactician's Manual have identical effect text and code (cooldownCut +1).

Evidence: docs/roguelike.md:1,3; app.hpp:159; run.cpp:189,228; git log 547ba90

## Why
This is minor clutter, and the duplicated effect looks unintentional (inferred).

## Payoff plan
Drop the unused enum value, retitle the doc, and decide whether the two cooldown effects should differ.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
