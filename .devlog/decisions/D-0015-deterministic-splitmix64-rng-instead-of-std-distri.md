---
id: D-0015
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
chosen: 1
---
# Deterministic splitmix64 Rng instead of std distributions

## Context
Run state is serialized and waves and shops are re-derived from `rng.state`.

Evidence: src/rogue/run.hpp:38; src/rogue/run.cpp:135-141

## Options
1. **Custom splitmix64 `Rng` with modulo range** — identical across compilers and web/desktop
2. **std::mt19937 with distributions** — standard, but distribution output differs between standard libraries

## Decision
Custom splitmix64 `Rng` with modulo range. The comment says 'Deterministic across compilers: no std distributions'. Run state must reproduce on both the Emscripten and native builds.

## Consequences
`range` uses `next() % n`, which has a tiny modulo bias (inferred, negligible).

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
