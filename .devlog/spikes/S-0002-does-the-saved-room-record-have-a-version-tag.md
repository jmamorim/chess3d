---
id: S-0002
type: spike
status: done
date: 2026-12-11T16:05
tags: [online, persistence]
links: [Q-0002]
---
# Does the saved room record have a version tag?

## Question
Q-0002, answered with option 1: check src/net/online.cpp for a version tag on the saved room record.

## Findings
- There is no explicit version number. A room is saved as `<host|guest> <w|b|-> <B|-> <tokens...>` (src/net/online.cpp:41-45).
- The format is versioned implicitly by one field. `openRoom` reads the third field; when it is not `B` or `-`, the record is treated as the old format from before battle mode went online, and the rest is read as moves (src/net/online.cpp:96-101). docs/online.md:73 describes this.
- The game record itself (`Game::encode`/`replay`) has no version either. A record that does not replay is refused, and the game stays as it was (docs/online.md:48).
- By contrast, the roguelike save has an explicit `kSerialVersion = 2` and rejects any other version (src/rogue/run.cpp:76,576).

## Outcome
No version tag. Compatibility rests on the one optional `B`/`-` field plus refusing records that don't replay. A future format change would need a new sentinel field or an explicit version prefix (Q-0002's option 2, not chosen).

## Notes
- 2026-12-11 16:05 · Investigated by Claude to act on Q-0002.
