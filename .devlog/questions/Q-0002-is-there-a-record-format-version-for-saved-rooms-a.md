---
id: Q-0002
type: question
status: answered
date: 2026-12-07T10:15
branch: main
tags: [core]
chosen: 1
---
# Is there a record-format version for saved rooms and replays?

## Context
Online rooms are saved in localStorage as token records (docs/online.md:5) and are replayed against current battle and ability rules. Nothing read in game.cpp versions the format, so a future balance change could invalidate saved rooms. I did not read src/net/online.cpp, so a version may be stored there.

## Options
1. **Check online.cpp for a version tag**
2. **Add a version prefix to the saved record**

## Answer
Check online.cpp for a version tag.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: the code and docs leave this undecided.
- 2026-12-11 16:01 · Answered with option 1.
- 2026-12-11 16:05 · Checked in S-0002: no version tag, only the optional B/- field (online.cpp:96-101).
