---
id: D-0026
type: decision
status: accepted
date: 2026-12-11T16:05
tags: [online, game, protocol]
links: [Q-0003]
chosen: 1
---
# How should resigning work?

## Context
Q-0003 chose to add a resign/forfeit message for players who abandon a game. Today a game ends only by checkmate, stalemate, repetition (a claimed one is recorded as a final `=` token: src/game/game.hpp:71) or a dead king in battle mode (src/game/game.cpp:126-128). Online, the end screen shows only a Menu button (src/ui/hud.cpp:105). A record that does not replay is refused (docs/online.md:48), so a new token has to be added to `Game::replay` on both sides.

Each option below adds a **Resign** button to the in-game HUD, with a confirm step. Resigning is allowed at any time, including during a pending battle and on the opponent's turn.

## Options
1. **Final record token, every mode** — `Game::resign(side)` records a final `Rw` or `Rb` token, like the `=` for a claimed draw. Online, it goes out as `turn <ply> Rw`, so it survives reload and resync, and the end screen shows "White resigned". It also works in hotseat and against the AI. Needs changes to game.cpp, the protocol doc and tests (tests/game.cpp round-trip).
2. **Final record token, online only** — same mechanism, but the button shows only in online games.
3. **Plain `resign` message, not recorded** — the opponent just sees "opponent resigned". Least code, but after a reload the game comes back as if nothing happened.

Recommendation: 1. It is the same pattern as the `=` token, and keeping the result in the record is the only way it survives a reload.

## Decision
Final record token, every mode.

## Consequences

## Notes
- 2026-12-11 16:05 · Opened by Claude to settle the design before building Q-0003's answer.
- 2026-12-11 16:05 · Accepted option 1.
- 2026-12-11 16:16 · Built in L-0019.
