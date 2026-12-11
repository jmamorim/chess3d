# Roguelike mode (design draft)

Status: implemented (menu, deploy, stage, shop, summary and saving). Numbers are starting values to tune after playtesting.

Roguelike is built on top of battle mode: everything in [battle-mode.md](battle-mode.md) applies unchanged. That covers duels on every capture with all skills and Ultimates, status effects, persistent damage, and board abilities and strikes with their cooldowns. The one exception is reinforcements: stages have none, so the run's balance stays as tuned (D-0030). Roguelike only adds the run around it (stages, gold, shop, items, relics), and its items and relics modify those battle-mode stats and abilities.

## Run loop

1. **Start:** you own 2 pawns and 1 knight, 6 gold, no relics.
2. **Deploy:** place pieces from your bench into your two back rows (ranks 1-2), up to the deploy cap. Press Start.
3. **Stage:** a battle-mode game against the AI's wave, which stands on ranks 7-8. You move first.
4. **Win** by eliminating every enemy piece: gold reward, then the shop.
5. **Lose** when you have no pieces left on the board, even if your bench still has pieces. The run ends and shows a summary: stages cleared, battles won, pieces lost and gold earned. Your best run is saved.
6. Stages are endless: shop → deploy → stage → ...

## Stage rules

- Battle-mode rules apply: every capture is a duel, damage persists, board abilities and strikes work, check rules are off, and promotion works (a pawn that reaches the far rank promotes).
- **Kings are ordinary pieces.** You can buy them and waves can contain them, but losing one ends nothing. Clearing the board is the only goal.
- A side with no legal move passes its turn.
- There is no turn limit.
- **Permadeath:** a piece that dies is gone for the run. Its item goes back to your item stash.

## Between stages

- **Health persists.** Pieces do not heal between stages on their own. Healing comes from potions, the Regen Charm, Vampiric Fang, Bloodlust and Field Medic.
- **Gold** for a cleared stage: 5 + stage/2 (rounded down), plus 1 interest per 5 gold you hold (max +3).
- **Deploy cap:** 4 pieces in stage 1, +1 every 2 stages, max 16.
- **Bench:** 6 slots. Pieces bought from the shop go to the bench, and you can swap board and bench pieces freely while deploying.
- **Item stash:** items not attached to a piece wait here, with no limit.
- **Sell:** a piece sells for half its price (rounded down). Its item goes back to the stash.

## Shop

Each shop offers 3 pieces, 3 items and 3 relics. **Reroll** costs 1 gold, +1 per reroll in the same shop.

| Piece | Price | Odds stages 1-4 | 5-9 | 10+ |
|---|---|---|---|---|
| Pawn | 2 | 50% | 25% | 10% |
| Knight | 4 | 20% | 25% | 25% |
| Bishop | 4 | 20% | 25% | 25% |
| Rook | 6 | 10% | 15% | 15% |
| King | 8 | 0% | 5% | 10% |
| Queen | 10 | 0% | 5% | 15% |

**Items** cost 3-6 gold. Each piece holds 1 item. Attach an item by clicking it, then a piece on the board or bench. Moving an item to another piece costs 1 gold.

| Item | Price | Effect |
|---|---|---|
| Healing Potion | 3 | used on purchase: fully heals one piece you pick (not held) |
| Iron Helm | 4 | +25% max HP |
| Whetstone | 4 | +3 ATK |
| Swift Boots | 4 | +3 SPD |
| Vampiric Fang | 5 | heals 25% of the damage it deals in battle |
| Thorn Mail | 5 | reflects 20% of the damage it takes |
| Ember Blade | 5 | its hits have a 30% chance to Burn 2 |
| Guardian Charm | 5 | starts every battle guarded |
| Royal Signet | 5 | starts every battle with 50 ultimate charge |
| Scholar's Tome | 5 | board ability cooldowns −1 turn |
| Regen Charm | 5 | heals 25% of max HP after each cleared stage |
| Phoenix Feather | 6 | once per stage, survives a lethal blow at 1 HP |
| Lucky Coin | 4 | +15% crit chance |
| Serrated Edge | 5 | its hits have a 30% chance to Bleed 2 |
| War Hammer | 6 | its hits have a 15% chance to Stun 1 |
| Executioner's Axe | 5 | +50% damage to targets below 30% HP |
| Quicksilver | 4 | starts every battle Hasted for 2 turns |
| Troll Blood | 5 | starts every battle with Regen for 3 turns |
| Berserker Mask | 5 | +50% ATK, −25% max HP |
| Tower Shield | 5 | +40% DEF, −3 SPD |

**Relics** cost 8-12 gold. They are passive and last the whole run, with no limit on how many you hold.

| Relic | Price | Effect |
|---|---|---|
| Golden Idol | 8 | +2 gold per cleared stage |
| Scavenger | 8 | +1 gold per enemy piece killed |
| Field Medic | 10 | after each cleared stage, 2 random wounded survivors heal fully |
| Reserve Barracks | 10 | +1 deploy cap |
| Quartermaster | 8 | +3 bench slots |
| Merchant's Ledger | 8 | shops offer 1 extra piece, and the first reroll is free |
| War Drum | 12 | all your pieces start battles empowered (+60% first hit) |
| Bloodlust | 10 | a piece of yours that wins a battle heals 30% of its max HP |
| Vanguard | 8 | your pawns have +50% max HP |
| Cavalry Banner | 8 | your knights get +3 ATK and +2 SPD |
| Overcharge | 10 | your pieces start battles with 30 ultimate charge |
| Field Promotion | 10 | your pawns promote on rank 7 |
| Last Stand | 10 | while you have one piece left on the board, it gets +50% ATK and DEF |
| Lucky Clover | 10 | all your pieces +10% crit chance |
| Glass Army | 12 | all your pieces +30% ATK, −20% max HP |
| Momentum | 10 | a piece of yours that wins a battle is empowered for its next battle |
| Siege Engineers | 8 | your rooks +4 ATK, +2 DEF |
| Cathedral Bells | 8 | your bishops +30% max HP and start battles with Regen for 2 turns |
| Royal Guard | 10 | your queens and kings +25% max HP and start battles guarded |
| Compound Interest | 8 | interest is capped at +6 instead of +3 |
| Treasure Map | 8 | elite stages (every 5th) pay +10 gold |
| Tactician's Manual | 10 | your board ability cooldowns −1 turn |

## Enemy waves

- Stage *n* has a **budget** of 3 + 2n points, so stage 1 has 5. The values are pawn 1, knight 3, bishop 3, king 4, rook 5, queen 9.
- The wave is bought randomly from the budget, with at most 16 pieces. Kings appear from stage 5. Queens appear from stage 8, and there is at most 1 queen before stage 15. Once 16 pieces would not use the budget, pawns are upgraded into stronger pieces. Late waves therefore get stronger, not just more crowded.
- **Elite waves** come every 5th stage (5, 10, 15, ...). The budget is the same, but every enemy piece carries one random held item from the item table.
- Enemy pieces start each stage at full HP. The enemy AI plays as in battle mode: it attacks with its healthiest attacker, uses abilities when they clearly help and fights its own battles.

## Interface

- **Menu:** a **Roguelike** button, with **Continue run** shown when a saved run exists.
- **HUD during a stage:** stage number, gold, deploy cap, and a row of relic icons with names on hover.
- **Deploy screen:** the board with ranks 1-2 highlighted, the bench as a row of slots below it, and the item stash beside it. Click a piece, then a square or slot, to place or swap it. Hovering a piece shows its HP, stats and item.
- **Shop screen:** cards for the pieces, items and relics, with Reroll and Continue buttons and your gold.
- **Saving:** the run is saved after each shop and each cleared stage (localStorage on the web, a file on desktop). Quitting mid-stage restarts that stage from its deploy screen when you continue.

## After playtesting version 1

- **Movement items** (approved, deferred): Spur (6 gold, can also move and capture like a knight) and Crown Shard (6 gold, can also move and capture one square in any direction). They need rules-engine and AI work.

## Not in this version

- online roguelike;
- bosses or map branching (events, rest sites), a candidate for later;
- unlocks between runs, a candidate for later.
