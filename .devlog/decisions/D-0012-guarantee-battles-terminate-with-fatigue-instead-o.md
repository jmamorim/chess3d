---
id: D-0012
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
commits: [74e756a]
links: [L-0008]
chosen: 1
---
# Guarantee battles terminate with fatigue instead of a turn cap

## Context
Two healers could stall forever.

Evidence: src/battle/battle.cpp:166-167; tests/battle.cpp:43-48

## Options
1. **Escalating fatigue after turn 12 (+15% per turn)** — keeps the fight playing out
2. **Hard turn limit or draw** — would need a tie-break rule

## Decision
Escalating fatigue after turn 12 (+15% per turn). The comment says 'two healers cannot stall forever'. tests/battle.cpp checks every pairing ends within 500 turns.

## Consequences
Rules always produce a winner, which the capture rules need: attacker wins to take the square, else the defender holds.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
