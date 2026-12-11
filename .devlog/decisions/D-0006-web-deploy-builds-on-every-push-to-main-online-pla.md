---
id: D-0006
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [core]
commits: [749ea4d]
links: [L-0006]
chosen: 1
---
# Web deploy builds on every push to main; online play is peer-to-peer with no game server

## Context
A static GitHub Pages deploy with no backend.

Evidence: .github/workflows/pages.yml:3-6; docs/online.md:3-7

## Options
1. **Emscripten build uploaded to Pages, with PeerJS WebRTC for online play**
2. **Hosted game server** — not chosen

## Decision
Emscripten build uploaded to Pages, with PeerJS WebRTC for online play. pages.yml:3-6 triggers on main. docs/online.md:3 says there is no game server and PeerJS's public server only introduces the peers. Online play is web-only, per commit 749ea4d.

## Consequences
There is no TURN relay, so strict NATs may fail (docs/online.md:7). Pages depends on the public PeerJS server.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
