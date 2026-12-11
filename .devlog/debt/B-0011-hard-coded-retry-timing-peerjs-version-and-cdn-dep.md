---
id: B-0011
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
---
# Hard-coded retry timing, PeerJS version and CDN dependency

## Shortcut
3 s retry constant, 500 ms close delay for a rejected guest, and a pinned unpkg script. A failed CDN load surfaces only as the error 'no-peerjs'.

Evidence: web/net.js:8,26,38-39; web/shell.html:14

## Why
Offline or CDN-blocked users cannot play online, and the app cannot self-host the library.

## Payoff plan
Vendor peerjs.min.js into the site build.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
