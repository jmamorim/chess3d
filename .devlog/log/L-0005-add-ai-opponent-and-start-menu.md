---
id: L-0005
type: log
date: 2026-11-13T13:08
branch: main
tags: [feature, ai, menu]
commits: [3c35f81]
---
# Add AI opponent and start menu

555+/20- across 6 files. New src/ai.cpp (+287) and src/ai.hpp (+61): alpha-beta with quiescence, piece-square tables, per-level time budget, explicit stack (README.md). tests/ai.cpp (+63). src/main.cpp +147 for the start menu. CMakeLists.txt and README.md updated (README: Easy/Medium/Hard; ctest runs perft, rules and AI tests).

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from commit 3c35f81.
