---
id: D-0002
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [core]
chosen: 1
---
# Weaker AI levels use a centipawn margin, not just shallow depth

## Context
Easy and Medium must make human-sized mistakes without hanging pieces.

Evidence: src/ai/ai.cpp:272-279,376-388; src/app/app.hpp:31

## Options
1. **Shallow depth plus a random move within marginCp of the best** — mistakes stay near-best
2. **Depth limit only** — deterministic and repetitive
3. **Random blunder injection** — can drop pieces or miss mates

## Decision
Shallow depth plus a random move within marginCp of the best. ai.hpp:15-17 describes the margin as how easier levels make human-sized mistakes. The root alpha is held at best minus margin (ai.cpp:278), and a found mate is always played (:377). Tests cover mate, queen capture and variety (tests/ai.cpp:46-62).

## Consequences
Levels are tuned with three numbers per level (app.hpp:31). Elo is measured externally (README.md:44-50), but the harness is not in the repo.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
