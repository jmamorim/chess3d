---
id: L-0022
type: log
date: 2026-12-11T16:38
tags: [battle, game, protocol, ui]
links: [D-0030]
---
# Add battle reinforcements

- Chess: `Position::attackers(square, side)` lists every attacking piece. It shares one scan with `attacked()`, which still stops at the first hit.
- Battle: commands `Assist1`/`Assist2` (kCommandCount 7), assist slots on `Fighter` (`ally`, `allyUsed`), `Battle::reinforce`, and `assistOf(type)` for names and text. Covering Fire is a new `covered` flag that halves the next landed hit in `hit()`. `aiChoice` calls Blessing or Covering Fire when hurt, King's Call when it fills the meter, and a hitting assist 35% of the time (from the AI's own dice stream).
- Game: `guards(from, cap, fighter)` empties the attacker's square, ranks Q R B N P K, then square, and keeps 2. `begin()` fills the slots unless the game is a roguelike stage. The record accepts digits 0-6.
- Online: `onCmd` accepts 0-6. An older build refuses a record or a `cmd` with 5 or 6.
- Arena: assist buttons (keys 6 and 7) in a row above the Ultimate bar, shown only for filled slots. Supporters are listed under each fighter's HP and dim when used.
- Tests: attackers (rules), guard choice, slots, assist replay and a refused digit 7 (game), single use, Covering Fire halving and the AI's Blessing (battle). Random playouts in tests/game.cpp now draw all 7 commands.
- Docs: battle-mode.md (rules table), online.md (digits), roguelike.md (no reinforcements), README, architecture/net-battle.md.

## Notes
