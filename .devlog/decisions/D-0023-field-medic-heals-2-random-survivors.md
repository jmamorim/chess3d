---
id: D-0023
type: decision
status: accepted
tags: [roguelike, design]
commits: [547ba90]
links: [S-0001, L-0014]
chosen: 2
date: 2026-11-26T09:29
branch: main
---
# Field Medic heals 2 random survivors

## Context
The draft relic Field Medic healed all survivors fully between stages.

Source: [Roguelike Design Review](https://claude.ai/artifact/QAdbtkCq4thVE9jMs4Q4wW), S-0001.

## Options
1. **Heal all survivors**
2. **Heal 2 random survivors fully**

## Decision
Heal 2 random survivors fully. Review comment: "this cant be all of the survivors make it like 2 random survivors heal fully".

## Consequences
docs/roguelike.md:77 (2 random wounded survivors).

## Notes
- 2026-12-07 10:19 · Backfilled by Claude from the vote and comment in the design review artifact.
