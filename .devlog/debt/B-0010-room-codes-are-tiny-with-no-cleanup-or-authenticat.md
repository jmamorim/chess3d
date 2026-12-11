---
id: B-0010
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
---
# Room codes are tiny, with no cleanup or authentication

## Shortcut
4-char codes from 32 symbols (about 1M ids) in the public PeerJS namespace. Saved rooms are never removed from localStorage. Any peer that knows the code can connect.

Evidence: web/net.js:6-7,72; web/net.js:79-80 (save without any removeItem); docs/online.md:12

## Why
Collisions or guessing are possible. Stale saves accumulate. The dice seed is derivable from the public code (inferred).

## Payoff plan
Longer codes or a secret token, plus pruning old chess3d:* keys.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
