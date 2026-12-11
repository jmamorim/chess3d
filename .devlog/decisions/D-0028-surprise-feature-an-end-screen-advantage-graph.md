---
id: D-0028
type: decision
status: accepted
date: 2026-12-11T16:21
tags: [ui, ai]
links: [L-0020]
chosen: 1
---
# Surprise feature: an end-screen advantage graph

## Context
The user asked me to pick something in the project and surprise them. The end screen already shows per-side stats, and the AI already has a search that can score positions.

## Options
1. **Advantage graph on the end screen** — score every position of the finished game with a depth-2 search and draw White's advantage over time, with the biggest swing marked and hover read-outs. Classic games only.
2. **Move list with notation** — a side panel listing the game's moves. Useful, but less of a surprise.
3. **Capture effects on the board** — a cosmetic shatter when a piece is taken. Hard to check without playing.

## Decision
Option 1. It reuses the engine, can be tested headless, and fits the space between the stats table and the buttons.

## Consequences
- The graph is hidden in battle and roguelike games, because the engine scores chess only and doesn't know HP or stage rules.
- Draws show no end screen today (`endScreen()` needs a winner), so a drawn game doesn't get a graph.

## Notes
- 2026-12-11 16:21 · Picked by Claude; the user delegated the choice.
