---
id: D-0008
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
commits: [749ea4d]
links: [L-0006]
chosen: 1
---
# Online is web-only; net bridge stubs out on desktop

## Context
The commit that introduced net.cpp made 'online functionality only available in the web'. On desktop the net calls are no-ops and the menu hides the room buttons.

Evidence: src/net/net.hpp:4-5; src/ui/hud.cpp:39; src/net/net.cpp:78-100

## Options
1. **EM_JS bridge to a JS PeerJS wrapper, with desktop no-op stubs** — no native networking dependency
2. **Native networking library for desktop too** — parity, but a bigger dependency and more work

## Decision
EM_JS bridge to a JS PeerJS wrapper, with desktop no-op stubs. Commit message 749ea4d and the net::available() gate at hud.cpp:39. Reason for avoiding native networking is inferred.

## Consequences
One code path in App with `net::available()` checks. Online protocol cannot be integration-tested natively.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
