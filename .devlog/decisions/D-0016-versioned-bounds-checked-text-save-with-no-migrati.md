---
id: D-0016
type: decision
status: accepted
date: 2026-12-07T10:15
branch: main
tags: [roguerenderui]
commits: [568653d]
links: [L-0015]
chosen: 1
---
# Versioned, bounds-checked text save with no migration

## Context
Adding items shifted the `ItemId::None` value (12 to 20), so old saves would decode wrong.

Evidence: src/rogue/run.cpp:76,576; git show 568653d

## Options
1. **Bump `kSerialVersion` to 2 and reject other versions** — safe, but old saves are dropped
2. **Write a migration** — preserves saves, more code

## Decision
Bump `kSerialVersion` to 2 and reject other versions. 568653d changed `kSerialVersion` from 1 to 2 in the same commit that expanded the enums. `deserialize` rejects a mismatched version and leaves the output untouched on failure. The reason for the bump is inferred from the diff.

## Consequences
A user with a v1 save loses 'Continue run' silently. Raw enum ints in the format mean every future reorder needs another bump.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude: inferred from the code and docs, not a recorded decision. Rationale may be reconstructed.
