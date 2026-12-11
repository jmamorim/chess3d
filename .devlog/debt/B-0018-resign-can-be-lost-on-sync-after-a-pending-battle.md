---
id: B-0018
type: debt
status: open
date: 2026-12-11T16:16
tags: [online, protocol]
links: [L-0019, D-0026]
---
# A resignation can be lost on sync if the receiver holds a pending battle

## What
When a player resigns mid-battle, their record drops the battle and ends in `Rw`/`Rb`. If the `turn` message is lost and the receiver is the host, it still holds the battle in its own record. `onSync` then sees a record that is neither an extension of its own nor one it adopts (only the guest adopts a diverging record), so the host keeps playing a game the other side has resigned. An older cached build also refuses any record with `Rw`/`Rb` (S-0002: no version tag).

## Why it was taken
A pending battle followed by a final token can't be written in the record, and a lost `turn` message on a live connection is rare. A fix would teach `onSync` to accept "their record = our record minus the pending battle, plus their own resign token".

## Notes
- 2026-12-11 16:16 · Taken knowingly while building L-0019.
