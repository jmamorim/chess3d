---
id: Q-0003
type: question
status: answered
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
chosen: 1
---
# What happens when a player abandons mid-battle or mid-game online?

## Context
docs/online.md states there is no clock and no undo online. Both players must confirm the outro, and the opponent's turn only arrives after their battle ends (online.cpp:155). The code and docs show no forfeit, timeout or resign path.

## Options
1. **Add a resign or forfeit message**
2. **Add a turn timeout**
3. **Leave it manual: wait or start a new room**

## Answer
Add a resign or forfeit message.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: the code and docs leave this undecided.
- 2026-12-11 16:01 · Answered with option 1.
- 2026-12-11 16:05 · Design opened as D-0026 before building.
- 2026-12-11 16:16 · Built in L-0019.
