---
id: L-0020
type: log
date: 2026-12-11T16:21
tags: [ui, ai]
links: [D-0028]
---
# Add the end-screen advantage graph

- `chess::whiteAdvantage(position, depth = 2)` in src/ai: a shallow search, in centipawns from White's point of view, clamped to ±1500 (mate = the cap). Positions with no move are scored directly. `Searcher::score()` exposes the last completed iteration's best.
- `App::drawAdvantage` in src/ui/hud.cpp, under the stats table in classic (non-battle, non-rogue) games. It computes about 8 ms of positions per frame, cached against the game record. A 120-position game took 293 ms on desktop in one go, which would have stalled the end screen. The graph sweeps in, marks the move that lost its own side the most (over 2 pawns) and shows "Move N side uci: +x.y" on hover.
- Tests: tests/ai.cpp checks that the start is about even, that a queen up is positive whoever is to move, and that White mated is −cap. README intro mentions the graph.

## Notes
