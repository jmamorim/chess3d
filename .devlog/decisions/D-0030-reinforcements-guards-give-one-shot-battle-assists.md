---
id: D-0030
type: decision
status: accepted
date: 2026-12-11T16:31
tags: [battle, game, protocol]
links: []
chosen: 1
---
# Reinforcements: guards give one-shot battle assists

## Context
In battle mode a capture becomes a 1-v-1 duel, and the rest of the board plays no part. The user asked for a more interesting battle-mode idea, and accepted this one in chat ("ok do it looks cool").

## Options
1. **Reinforcements** — when a battle starts, each friendly piece that attacks or guards the contested square (by chess rules) gives its side one assist, usable once in that battle. The assist depends on the guard's type:
   - Pawn: Pike Jab, a small hit that ignores Guard.
   - Knight: Flank, a hit that ignores defense, Bleed 1.
   - Bishop: Blessing, heal 20%.
   - Rook: Covering Fire, the next hit taken is halved.
   - Queen: Command, a 1.2x hit.
   - King: Rally, +30 Ultimate meter.

   Each side gets at most 2. The supporters are shown as icons beside each fighter.

## Decision
Option 1, as proposed in chat.

Details I settled while planning (say so in a note to change any):
- Guards are counted on the position before the capture, with the attacker's square emptied, so a battery behind the attacker counts. The two fighters don't count.
- With more than 2 guards, the most valuable ones join (queen, rook, bishop, knight, pawn, king), ties by square.
- Battle mode only. Roguelike stages are unchanged for now, because their balance is tuned by playtests (Q-0007).
- An assist is a new battle command, so the record format changes. An older build refuses a record that holds one, the same as with Resign.
- The AI uses an assist when it helps: a heal when hurt, a hit otherwise.

## Consequences

## Notes
- 2026-12-11 16:31 · Accepted by the user in chat; recorded by Claude.
- 2026-12-11 16:38 · Settled while building (Claude): an assist takes the turn, like any command. Names changed to avoid clashes with existing ones: Pike Jab → Pike Thrust (Pike Jab is the pawn strike), Command → Royal Order, Rally → King's Call (Rally is the pawn skill). Pike Thrust never misses (it reuses the "sure" hit). Record digits 5 and 6 are slot 1 and 2. Built in L-0022.
