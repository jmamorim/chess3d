---
id: B-0007
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
---
# Online protocol has no automated tests

## Shortcut
extendsRecord, onSync, onTurn and onCmd live in App (raylib-dependent) or an anonymous namespace. net.js has no tests. Only record replay (game_test) is covered.

Evidence: grep of tests/ finds no sync/onTurn/onCmd/extendsRecord; src/net/online.cpp:13,129-197

## Why
The reconnect, desync and host-wins rules in docs/online.md can regress silently.

## Payoff plan
Move record-merge and message validation into a raylib-free class in the chess library, then unit-test it. Add a scripted two-peer test.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
