---
id: I-0002
type: incident
status: resolved
date: 2026-11-26T11:31
branch: main
tags: [bugfix]
commits: [547ba90]
links: [L-0014]
---
# Roguelike dynamic resolution issue and bugged sell button

## Impact
Per the commit message of 547ba90 only: roguelike mode had a dynamic resolution issue and the sell button was bugged. Not verified in code.

## Timeline
- 2026-11-26 11:31 · fixed in 547ba90

## Root cause
Not established from the hunks read (commit message is the only evidence).

## Fix
Commit message says fixed; the sell-button and resolution code changes were not located in the hunks read. Layout changes in src/ui/hud.cpp (rogue button row width, room buttons moved to cy+250) are visible but not confirmed as this fix.

## Follow-ups
—

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
