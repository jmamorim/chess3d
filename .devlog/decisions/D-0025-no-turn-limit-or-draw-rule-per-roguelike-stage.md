---
id: D-0025
type: decision
status: accepted
tags: [roguelike, design]
commits: [547ba90]
links: [S-0001, L-0014]
chosen: 2
date: 2026-11-26T09:33
branch: main
---
# No turn limit or draw rule per roguelike stage

## Context
The draft had no turn limit, and noted that a stalled stage (two pieces dancing forever) would need a draw rule later.

Source: [Roguelike Design Review](https://claude.ai/artifact/QAdbtkCq4thVE9jMs4Q4wW), S-0001.

## Options
1. **No turn limit; add a draw rule later if needed**
2. **No turn limit and no draw rule**

## Decision
No turn limit and no draw rule. The vote was Dislike, with the comment "i dont think this scenario would ever happen", which reads as rejecting the need for a draw rule.

## Consequences
docs/roguelike.md:21 says there is no turn limit. A stalled stage has no way out; if it happens in playtesting, reopen this decision.

## Notes
- 2026-12-07 10:19 · Backfilled by Claude from the vote and comment in the design review artifact.
