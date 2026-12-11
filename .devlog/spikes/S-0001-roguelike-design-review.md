---
id: S-0001
type: spike
status: done
tags: [roguelike, design]
commits: [547ba90]
links: [L-0014, Q-0006, Q-0008]
date: 2026-11-26T09:23
branch: main
---
# Roguelike design review

## Question
Which rules should roguelike mode v1 have? Claude drafted the rules (later docs/roguelike.md) as an interactive review page, and each rule was marked Like or Dislike, with comments.

Artifact: [Roguelike Design Review](https://claude.ai/artifact/QAdbtkCq4thVE9jMs4Q4wW), run 2026-11-26 09:23–09:33 local, about two hours before commit 547ba90.

## Findings
59 rules were voted on: 54 Like and 5 Dislike, and 7 of the rules were changed by a vote or a comment. The base was battle mode. The run was a loop of deploy, stage and shop, with endless stages, wave budgets of 3 + 2n points, elite waves every 5th stage, 13 relics and 12 items.

Changes to the draft:
- **Healing:** persistent health instead of 50% healing between stages; healing comes from items (D-0019)
- **Shop:** 3 pieces, 3 items and 3 relics instead of 3/2/1 (D-0020)
- **Kings:** an ordinary piece, which can be bought and appears in waves (D-0021)
- **Permadeath:** the piece is lost, but its item goes back to the stash (D-0022)
- **Field Medic:** fully heals 2 random survivors instead of all of them (D-0023)
- **Spur and Crown Shard:** approved, but deferred until v1 has been playtested (D-0024)
- **Turn limit:** none, and no draw rule; a stalled stage is judged unlikely (D-0025)

Kept as proposed: you lose when the board is empty, even with a bench. Comment on bosses, map branching and unlocks: "could be interesting in the future".

## Outcome
Done. All 7 changes are in docs/roguelike.md (lines 19, 21, 22, 26, 35, 77, 115) and were implemented in 547ba90 (L-0014). Balance numbers are still marked "starting values to tune after playtesting".

## Notes
- 2026-12-07 10:19 · Backfilled by Claude from the artifact and its saved votes (https://claude.ai/artifact/QAdbtkCq4thVE9jMs4Q4wW).
