---
id: D-0019
type: decision
status: accepted
tags: [roguelike, design]
commits: [547ba90]
links: [S-0001, L-0014]
chosen: 2
date: 2026-11-26T09:26
branch: main
---
# Persistent health between roguelike stages

## Context
The draft had survivors heal 50% of their missing HP after each stage.

Source: [Roguelike Design Review](https://claude.ai/artifact/QAdbtkCq4thVE9jMs4Q4wW), S-0001.

## Options
1. **Partial heal** — survivors heal 50% of missing HP
2. **Persistent health** — no automatic healing; healing comes from items and relics

## Decision
Persistent health. Review comment: "persistent health and we can have items for healing".

## Consequences
Healing Potion and Regen Charm were added; health persists between stages (docs/roguelike.md:26).

## Notes
- 2026-12-07 10:19 · Backfilled by Claude from the vote and comment in the design review artifact.
