---
id: L-0019
type: log
date: 2026-12-11T16:16
tags: [game, online, ui]
links: [Q-0003, D-0026, D-0027, B-0018]
---
# Add resign

- `Game::resign(side)` records a final `Rw`/`Rb` token. It drops a pending battle and is refused in a roguelike stage. `over()`/`winner()` count it, and `undo()` won't take it back.
- In replay, a resign token passes the side check by its own colour, not by the side to move, so a peer can resign off turn.
- App: a Resign (X) button at the bottom right of the HUD and an Enter/Esc confirm overlay with Resign/Cancel buttons. Both are handled before the battle and the input lock. Hotseat resigns the side to move, and AI/online games resign the human's side.
- online.cpp `onTurn` takes `Rw`/`Rb` before the usual gate: only the sender's own side, on any turn, and mid-battle.
- HUD banner and end screen: "White resigned". Docs: docs/online.md (turn message, record tokens) and the README controls table.
- Tests: tests/game.cpp, a resignation block (record, off-turn, wrong side refused, no undo, pending battle dropped, stage refused).

## Notes
