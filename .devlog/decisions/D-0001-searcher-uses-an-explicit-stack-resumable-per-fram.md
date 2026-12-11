---
id: D-0001
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [core]
chosen: 1
---
# Searcher uses an explicit stack, resumable per frame

## Context
The web build is single-threaded, and a recursive search would freeze rendering for the whole think time.

Evidence: src/ai/ai.hpp:21; src/app/app.cpp:43

## Options
1. **Explicit Frame stack with step(sliceMs)** — resumable at any node, but more complex than recursion
2. **Recursive alpha-beta in a thread** — simpler, but needs pthreads/SharedArrayBuffer on web
3. **Recursive search with a short budget** — freezes the UI

## Decision
Explicit Frame stack with step(sliceMs). ai.hpp:21-23 says it is so a single-threaded caller (the WASM build) can keep rendering. The app steps it for 8 ms per frame (app.cpp:43, 265). Rejected options are inferred, not documented.

## Consequences
Search code is a hand-rolled state machine (ai.cpp:241-306). Frames copy `Position` and a move vector, and there is no transposition table.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
