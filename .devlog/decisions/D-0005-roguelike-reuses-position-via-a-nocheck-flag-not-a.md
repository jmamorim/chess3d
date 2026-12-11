---
id: D-0005
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [core]
chosen: 1
---
# Roguelike reuses Position via a noCheck flag, not a separate engine

## Context
Roguelike stages need kings that are capturable and no castling or check rules.

Evidence: src/chess/chess.hpp:48-51; src/chess/chess.cpp:232,290

## Options
1. **Flags on Position (`noCheck`, `earlyPromoWhite`) branching inside the shared engine**
2. **A separate move generator for stages**

## Decision
Flags on Position (`noCheck`, `earlyPromoWhite`) branching inside the shared engine. chess.hpp:48-51 adds the flags. `legalMoves` returns the pseudo-legal moves when `noCheck` is set (chess.cpp:290). The AI and Game branch on the same flag (ai.cpp:168,199,320; game.cpp:217). Why this was chosen over a separate generator is not stated; inferred.

## Consequences
Special cases are spread across chess, ai and game. `hashOf` and `key()` ignore both flags.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
