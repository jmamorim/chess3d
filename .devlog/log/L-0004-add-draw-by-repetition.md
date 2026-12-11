---
id: L-0004
type: log
date: 2026-11-13T13:01
branch: main
tags: [feature, rules, repetition]
commits: [ffe5972]
---
# Add draw by repetition

Commit message is a stray shell command (no real message). Actual diff (108+/6-, 6 files): src/chess.hpp adds Status::Repetition and a PositionKey struct (placement, side, castling, en-passant only when an en-passant capture is legal, per comment citing FIDE 9.2) with operator==; src/chess.cpp adds Position::key(); src/main.cpp +24 wiring; CMakeLists.txt +3; tests/rules.cpp +56 new repetition tests; README.md reworded to say claimable on third occurrence, automatic on fifth.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from commit ffe5972.
