---
id: B-0009
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
---
# Protocol sending split across two files; net.hpp comment stale

## Shortcut
`cmd` is sent from battle_scene.cpp:242 while the other messages are built in online.cpp. net.hpp and docs/online.md say everything is a no-op on desktop, but net.cpp:125+ implements file-backed load/save for the roguelike save.

Evidence: src/battle/battle_scene.cpp:241-242; src/net/net.hpp:4-5; docs/online.md:11; src/rogue/rogue_screens.cpp:115-120

## Why
Message formats are harder to find. The net module doubles as a generic persistence layer, which is not reflected in its name.

## Payoff plan
Add sendCmd() in online.cpp. Split persistence into its own storage module and fix the comments.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
