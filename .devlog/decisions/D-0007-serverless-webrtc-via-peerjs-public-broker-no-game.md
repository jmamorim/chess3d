---
id: D-0007
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
commits: [749ea4d]
links: [L-0006]
chosen: 1
---
# Serverless WebRTC via PeerJS public broker, no game server

## Context
Online play needed to work from a static GitHub Pages deploy. The host registers a deterministic peer id from the room code and the guest connects to it.

Evidence: docs/online.md:3-5; web/net.js:2-3; .github/workflows/pages.yml; web/shell.html:14

## Options
1. **PeerJS public broker + direct data channel** — no server to run, but depends on a free third-party broker and has no TURN relay
2. **Own game server or relay** — reliable and authoritative, but needs hosting

## Decision
PeerJS public broker + direct data channel. docs/online.md says 'There is no game server'. The pages.yml workflow only publishes a static site. Rationale beyond that is inferred.

## Consequences
docs/online.md admits strict NATs may fail because no TURN relay is configured. Availability depends on the public PeerJS server and on unpkg.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
