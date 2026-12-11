---
id: L-0015
type: log
date: 2026-11-27T16:16
branch: main
tags: [feature, roguelike, items, battle]
commits: [568653d]
---
# New relics and items; crit, bleed, stun, execute

242+/10- across 10 files. src/rogue/run.cpp (+51/-), src/rogue/run.hpp (+11/-), src/game/game.cpp +1, src/game/game.hpp +1, tests/battle.cpp +64, tests/game.cpp +19, tests/roguelike.cpp +70. Adds item entries (e.g. Lucky Coin: +15% crit chance; Serrated Edge: 30% chance to Bleed 2; War Hammer: 15% chance to Stun 1; Executioner's Axe: +50% damage to targets below 30% HP) and bumps kSerialVersion 1 to 2 (src/rogue/run.cpp:76).

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from commit 568653d.
