---
id: D-0021
type: decision
status: accepted
tags: [roguelike, design]
commits: [547ba90]
links: [S-0001, L-0014]
chosen: 2
date: 2026-11-26T09:24
branch: main
---
# Kings are ordinary pieces in roguelike

## Context
The draft had no kings on either side.

Source: [Roguelike Design Review](https://claude.ai/artifact/QAdbtkCq4thVE9jMs4Q4wW), S-0001.

## Options
1. **No kings**
2. **King is an ordinary piece**

## Decision
King is an ordinary piece. Review comments: "a king it just like the other pieces on this mode" and, on shop prices, "the king is a piece here too".

## Consequences
Kings cost 8 gold in the shop, are worth 4 budget points in waves, appear from stage 5, and losing one ends nothing (docs/roguelike.md:19,43,100-101).

## Notes
- 2026-12-07 10:19 · Backfilled by Claude from the vote and comment in the design review artifact.
