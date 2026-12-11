---
id: D-0029
type: decision
status: accepted
date: 2026-12-11T16:24
tags: [ui, ai]
links: [L-0021, D-0028]
chosen: 1
---
# Second surprise: an H hint shown on the board

## Context
The user asked for another surprise after the advantage graph (D-0028). The engine already searches, and the board already draws discs for legal targets.

## Options
1. **H hint** — the engine searches the player's position for up to 1 s and draws a pulsing trail of dots from the piece to its best square. Classic offline games only.
2. **End screen for draws** — today a drawn game shows no end screen. Useful, but small.
3. **Move list panel** — less visible.

## Decision
Option 1. It reuses the engine, is visible straight away, and fits next to the D draw-claim line in the HUD.

## Consequences
- Hidden online (it would be cheating) and in battle and roguelike games (the engine knows chess only).
- It uses its own Searcher, so it never disturbs the AI opponent's search. A hint is tied to the record it was asked for and disappears once the position changes.

## Notes
- 2026-12-11 16:24 · Picked by Claude; the user delegated the choice.
- 2026-12-11 16:42 · The user asked to remove the hint ("remove the hint thing"); removed in L-0023.
