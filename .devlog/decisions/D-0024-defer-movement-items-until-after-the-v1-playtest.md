---
id: D-0024
type: decision
status: accepted
tags: [roguelike, design]
commits: [547ba90]
links: [S-0001, L-0014]
chosen: 2
date: 2026-11-26T09:32
branch: main
---
# Defer movement items until after the v1 playtest

## Context
Spur (moves like a knight) and Crown Shard (moves one square in any direction) change movement rules, which needs work in the rules engine and AI.

Source: [Roguelike Design Review](https://claude.ai/artifact/QAdbtkCq4thVE9jMs4Q4wW), S-0001.

## Options
1. **Include in v1**
2. **Approve, but ship v1 without them**

## Decision
Approve, but ship v1 without them. Review comment: "make the first version without these ... after playtesting the first version we can add these items". A notice was added to the artifact.

## Consequences
Listed as approved and deferred in docs/roguelike.md:115. Q-0006 asks when to add them.

## Notes
- 2026-12-07 10:19 · Backfilled by Claude from the vote and comment in the design review artifact.
