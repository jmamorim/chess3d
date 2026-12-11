---
id: D-0022
type: decision
status: accepted
tags: [roguelike, design]
commits: [547ba90]
links: [S-0001, L-0014]
chosen: 2
date: 2026-11-26T09:25
branch: main
---
# Permadeath keeps the dead piece item

## Context
The draft lost a dead piece together with its item.

Source: [Roguelike Design Review](https://claude.ai/artifact/QAdbtkCq4thVE9jMs4Q4wW), S-0001.

## Options
1. **Lose piece and item**
2. **Lose piece, item returns to stash**

## Decision
Lose piece, item returns to stash. Review comment: "you get the items back it would be to punishing to lose the items".

## Consequences
An item stash with no limit was added; selling also returns the item (docs/roguelike.md:22,30-31).

## Notes
- 2026-12-07 10:19 · Backfilled by Claude from the vote and comment in the design review artifact.
