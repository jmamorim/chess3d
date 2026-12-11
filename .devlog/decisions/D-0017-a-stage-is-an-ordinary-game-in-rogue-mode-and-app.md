---
id: D-0017
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
commits: [547ba90]
links: [L-0014]
chosen: 1
---
# A stage is an ordinary Game in rogue mode, and App routes by flags

## Context
Stages must reuse battle mode, the AI, animations and the end screen, while deploy, shop and summary are new full-screen views.

Evidence: src/rogue/rogue_screens.cpp:1-3; src/app/app.cpp:296-314,190-192

## Options
1. **Reuse `game_` with `resetRogue`, plus a separate `RogueScreen` enum checked in a fixed ladder** — maximal reuse
2. **A separate stage game object and a separate state machine** — cleaner, but duplicates battle flow

## Decision
Reuse `game_` with `resetRogue`, plus a separate `RogueScreen` enum checked in a fixed ladder. The rogue_screens.cpp header says the stage is an ordinary game_ played by app.cpp code, and the file only sets it up and watches it end. The `update` and `draw` ladders pick the screen.

## Consequences
Many `game_.rogue()` special cases are scattered across app.cpp, hud.cpp and board_view.cpp (undo disabled, no battleOverride, a Check highlight skipped, stats counted differently).

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
