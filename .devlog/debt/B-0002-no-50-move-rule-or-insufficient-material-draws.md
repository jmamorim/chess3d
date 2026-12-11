---
id: B-0002
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [core]
---
# No 50-move rule or insufficient-material draws

## Shortcut
Only checkmate, stalemate and repetition end a game. The README lists the rest under 'Not yet'. `fromFen` ignores the halfmove clock, and Position has no such field.

Evidence: README.md:86; src/chess/chess.cpp:94-127; src/chess/chess.hpp:21

## Why
Dead-drawn endings continue forever, apart from repetition.

## Payoff plan
Add a halfmove counter to Position and a material check in Game::refresh.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
