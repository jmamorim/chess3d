---
id: D-0027
type: decision
status: accepted
date: 2026-12-11T16:07
tags: [rogue, game, ui]
links: [D-0026, Q-0003]
chosen: 1
---
# What does Resign do in a roguelike stage?

## Context
D-0026 adds a Resign button to every mode. A roguelike stage is also a `Game`, but in rogue mode `over()` and `winner()` only count pieces and ignore the status (src/game/game.cpp:127,132-136). A resignation would therefore not end a stage unless those branches change. In a stage the only exit today is Esc or R to the menu. The stage is not saved mid-way, so coming back resumes at the Deploy save with a fresh roll of the same wave (D-0014).

Defaults I will use unless you object in a note. They are implementation details that D-0026 leaves open:
- Hotseat: the side to move resigns. Against the AI and online, the human's side resigns, even on the opponent's turn.
- Resigning during a pending battle drops that battle. The record is the moves before it plus `Rw`/`Rb`, because a pending battle followed by a final token can't be written in the record.
- A resigned game is final: the end screen shows "White resigned · Black wins", with Rematch and Menu as now. There is no undo of a resignation.
- Resignation is a separate flag, not a new `Status` value, so the HUD banner switch is left alone.
- The button sits at the bottom right of the HUD, with key X as a shortcut (X is unused), and a "Resign? Enter = yes, Esc = no" overlay. It is handled before the input lock, so it works on the opponent's turn.
- An older build that receives `Rw`/`Rb` refuses the record, so the resignation is lost on that side (S-0002: the record has no version tag).

## Options
1. **Hide Resign in roguelike stages** — one `!game_.rogue()` guard, the same pattern undo already uses. Leaving a stage stays as it is now: back to the menu, and the wave is replayed from the Deploy save.
2. **Resign = stage lost, run over** — the rogue branches of `over()`/`winner()` count the resignation, `resolveStage` takes its loss path and `endRun()` deletes the save and records the best stage. The confirm text warns "This ends the run." Only `Rw` is possible, because the AI is always Black.

Recommendation: 1. The menu already lets the player leave a stage without losing the run, so Resign would only add a way to end the run on purpose. That fits permadeath, but it is a second "leave" button with a harsher meaning.

## Decision
Hide Resign in roguelike stages.

## Consequences

## Notes
- 2026-12-11 16:07 · Opened by Claude: the blast-radius map for D-0026 showed that the roguelike case and a few details were not settled.
- 2026-12-11 16:13 · Accepted option 1.
- 2026-12-11 16:16 · Built in L-0019.
