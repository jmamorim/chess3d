---
id: D-0014
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
commits: [547ba90]
links: [L-0014]
chosen: 1
---
# Save the deploy phase before rolling the wave

## Context
The wave consumes the run rng. Saves must be resumable and not allow rerolling the enemy by reloading.

Evidence: src/rogue/rogue_screens.cpp:124,194

## Options
1. **Save before makeWave so the same wave is re-rolled on resume** — deterministic, needs no wave in the save format
2. **Serialize the wave into the save** — explicit, but a bigger format

## Decision
Save before makeWave so the same wave is re-rolled on resume. Code comment: the deploy save is written before the wave is rolled, so resuming rolls the very same wave. The stage seed is also derived without advancing the run rng so the save stays valid.

## Consequences
The wave is not stored. Any change to makeWave or its rng use would silently alter resumed runs.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
