---
id: L-0014
type: log
date: 2026-11-26T11:31
branch: main
tags: [feature, roguelike, hud, bugfix]
commits: [547ba90]
---
# Roguelike mode (in development) and HUD fixes

3184+/69- across 23 files. New src/rogue/run.hpp (+136), tests/roguelike.cpp (+565), tests/game.cpp (+278), tests/battle.cpp (+114), tests/ai.cpp (+47), src/ui/hud.cpp (+46/-). hud.cpp diff adds a Roguelike button plus a 'Continue run' button when a save exists, moves room buttons down (cy+200 to cy+250), adds rogue-specific end-screen text ('Stage cleared +N gold' / 'Your army has fallen') and a rogue-specific help line. Message also says the dynamic resolution issue on roguelike and a bugged sell button were fixed; the sell-button code was not located in the hunks read.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from commit 547ba90.
- 2026-12-07 10:19 · Design behind this commit: S-0001 (Roguelike Design Review artifact), D-0019..D-0025.
