---
id: Q-0009
type: question
status: answered
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
chosen: 2
---
# Should mid-deploy and mid-shop state be persisted?

## Context
The docs say quitting mid-stage restarts that stage from its deploy screen and say nothing about unsaved deploy edits. The code saves only at transitions, so it is undecided whether losing edits is intended.

## Options
1. **Save on every change**
2. **Keep transition-only saves**

## Answer
Keep transition-only saves.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: the code and docs leave this undecided.
- 2026-12-11 16:00 · Answered with option 2.
- 2026-12-11 16:05 · Nothing to build. B-0012 now describes an accepted behaviour; mark it paid if you agree.
