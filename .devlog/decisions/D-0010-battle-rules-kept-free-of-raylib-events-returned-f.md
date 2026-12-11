---
id: D-0010
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
commits: [67ee755]
links: [L-0012]
chosen: 1
---
# Battle rules kept free of raylib; events returned for the app to animate

## Context
The Battle class returns Events and the scene only plays them. A comment says this is so the rules can be tested headless. Scene time scales (fast-forward, slow-mo) never change rules.

Evidence: src/battle/battle.hpp:2-3; CMakeLists.txt:19-20; docs/battle-mode.md:63

## Options
1. **Pure rules lib returning an event list + separate animation layer** — headless-testable, replay-safe
2. **Rules mixed with animation timing** — simpler but not testable or replayable

## Decision
Pure rules lib returning an event list + separate animation layer. battle.hpp:2-3 states it. CMakeLists.txt:19 puts battle.cpp in the raylib-free `chess` library. docs say animations never change rules, dice or protocol.

## Consequences
FX is purely cosmetic (battle_fx.cpp:3). Per-ability animation logic switches on type and command.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
