---
id: D-0018
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
commits: [547ba90]
links: [L-0014]
chosen: 1
---
# Immediate-mode UI with per-frame hit lists

## Context
The raylib UI must work at any window size, including the web canvas.

Evidence: src/rogue/rogue_screens.cpp:70,306,583,783; git log 547ba90

## Options
1. **Layout functions return `RogueHit` rect lists reused by update and draw, with blocker entries for priority** — one source of truth for layout
2. **Hard-coded rectangles per screen** — simpler, but the commit message says a fixed layout broke at dynamic resolution

## Decision
Layout functions return `RogueHit` rect lists reused by update and draw, with blocker entries for priority. 547ba90's message mentions an issue with dynamic resolution and a bugged sell button. The hit lists and the comment 'Sell hits precede their Roster row for hit-test priority' show the fix.

## Consequences
`deployHits` is recomputed several times per frame (update, draw and `deployCamera`). Pixel constants are scattered.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
