---
id: D-0011
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
commits: [633480a]
links: [L-0009]
chosen: 1
---
# Separate RNG stream for AI choices; portable PRNG math

## Context
Asking the AI for a choice must not shift the shared dice, and float output must be identical across browsers and builds.

Evidence: src/battle/battle.hpp:124-128; src/battle/battle.cpp:64

## Options
1. **aiRng_ stream + hand-rolled unit() over mt19937** — replays stay exact
2. **uniform_real_distribution on one stream** — simpler but implementation-defined, can desync peers

## Decision
aiRng_ stream + hand-rolled unit() over mt19937. Comments at battle.hpp:125 and :127 give both reasons.

## Consequences
Determinism is a hard invariant: any change to the draw order in `hit/act` breaks saved rooms and old records (inferred from the replay design).

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
