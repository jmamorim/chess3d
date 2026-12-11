---
id: Q-0004
type: question
status: answered
date: 2026-12-07T10:15
branch: main
tags: [netbattle]
chosen: 2
---
# Should a TURN relay be added for strict NATs?

## Context
docs/online.md says players behind strict NATs may fail to connect because no TURN relay is configured. Nothing in the repo says whether this is acceptable or planned.

## Options
1. **Configure a free or self-hosted TURN server in the PeerJS options**
2. **Keep the limitation and document it**

## Answer
Keep the limitation and document it.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: the code and docs leave this undecided.
- 2026-12-11 16:01 · Answered with option 2.
- 2026-12-11 16:05 · Done in L-0018: README states the NAT limitation (docs/online.md:5 already did).
