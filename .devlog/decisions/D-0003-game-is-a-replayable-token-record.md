---
id: D-0003
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [core]
chosen: 1
---
# Game is a replayable token record

## Context
Online battle play and room resume need identical state on both peers with a small wire format.

Evidence: src/game/game.hpp:2,89-93; src/game/game.cpp:158-169,508-518

## Options
1. **Space-separated token record, with encode() and replay() rebuilding all state**
2. **Serialise full state** — larger, and the peers can drift
3. **Authoritative server** — the project deliberately has none

## Decision
Space-separated token record, with encode() and replay() rebuilding all state. game.hpp:2-3 says every turn is recorded as a token so a game can be sent and replayed to exactly the same state. Battles are seeded via `battleSeed(base, ply)` from a hash of the room code, so both sides get the same RNG. `replay` takes a `side` argument to reject peer records that act for us (game.hpp:90-93).

## Consequences
Any change to battle or ability rules breaks the replay of saved rooms (inferred: a version field is not visible in game.cpp). Tests assert replay equality (tests/game.cpp:79-110).

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
