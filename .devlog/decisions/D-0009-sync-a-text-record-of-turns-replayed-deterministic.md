---
id: D-0009
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
commits: [67ee755]
links: [L-0012]
chosen: 1
---
# Sync a text record of turns, replayed deterministically, not a state snapshot

## Context
Both peers replay the same tokens with dice seeded from the room code. This gives reload resume (saved in localStorage) and cheap validation.

Evidence: docs/online.md:49-55; src/game/game.cpp:26-37; src/net/online.cpp:129-147; tests/game.cpp:83-140

## Options
1. **Token record + seeded dice + replay** — tiny messages, resumable, self-validating, but dice outcomes are predictable by both players
2. **Send the full state or the battle outcome** — simpler receiver, but needs trust and a bigger wire format

## Decision
Token record + seeded dice + replay. docs/battle-mode.md says 'dice are seeded from the room code, so a reload replays every battle exactly'. tests/game.cpp checks that replay reproduces identical state. Every incoming message is validated before it is applied.

## Consequences
Record format is also the save format (an old saved format is explicitly tolerated). Host's record and battle flag win on disagreement (online.cpp:126-128).

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
