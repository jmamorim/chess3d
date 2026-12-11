---
id: B-0017
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
---
# Save compatibility policy is reject-only, and shop item odds are uniform

## Shortcut
`deserialize` only accepts exactly `kSerialVersion`; there is no migration path. Shop items use `r.rng.range(kItemCount)` (uniform), while pieces are weighted by stage band.

Evidence: src/rogue/run.cpp:112,576; docs/roguelike.md (item table has no odds column)

## Why
Every enum change invalidates saved runs silently, and all items are equally likely regardless of price or stage.

## Payoff plan
Add a version-migration step, or tell the user when a save is discarded. Add item weights if playtesting shows imbalance.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
