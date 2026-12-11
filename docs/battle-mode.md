# Battle mode

Turn on **Battle mode** in the menu before starting a hotseat, vs-AI or online game. Every capture becomes a turn-based duel in an arena: the capturing piece strikes first, and each turn a fighter picks **Attack**, one of its two **skills** (each with its own 2-turn cooldown), **Guard** (half damage until its next turn, plus a small heal) or, once its meter is full, its **Ultimate**. Each fighter's name, HP bar, ultimate meter and active effects (with turns left) float over it. Against the AI, the AI fights its own battles. In an online room the host's Battle mode toggle at **Create room** decides and the guest follows; each player commands only their own fighter, and the dice are seeded from the room code, so a reload replays every battle exactly.

| Piece | HP | ATK | DEF | SPD | Skill 1 | Skill 2 |
|---|---|---|---|---|---|---|
| Pawn | 40 | 10 | 4 | 5 | Valiant Strike: 2.2x power, 35% to miss | Rally: heal 15%, next hit +60% |
| Knight | 60 | 13 | 6 | 9 | Leap Strike: 1.3x power, ignores defense, Bleed 2 | Feint: 75% dodge against the next hit |
| Bishop | 55 | 12 | 5 | 7 | Mend: heal 40% of max HP | Drain: 1.0x hit, heal half the damage dealt |
| Rook | 80 | 14 | 9 | 3 | Bulwark: block 75% of the next hit and strike back | Ram: 1.8x power, 20% to miss, 35% to Stun |
| Queen | 95 | 17 | 8 | 7 | Royal Storm: three hits at 0.6x power | Dominate: 1.2x hit, Weakened for the enemy's next action |
| King | 100 | 12 | 10 | 4 | Decree: 1.5x power, Exposed 2 | Royal Guard: heal 20% and guard |

**Ultimates.** The meter fills from damage dealt (3 per HP), damage taken (2 per HP) and 10 per turn; at 100 the Ultimate is ready and using it empties the meter.

| Piece | Ultimate | Effect |
|---|---|---|
| Pawn | En Passant | 2.0x, ignores defense, can't miss and goes through guard and dodges; Bleed 2 |
| Knight | Fork | two hits at 1.0x ignoring defense; Stun if both land |
| Bishop | Holy Fire | 1.4x hit and Burn 3; the bishop gains Regen 3 |
| Rook | Siege | 2.4x, ignores defense, 10% to miss; Exposed 3 |
| Queen | Checkmate | four hits at 0.7x, then Weakened 2 and Exposed 2 |
| King | Divine Right | clears its debuffs, heals 30%, Regen 3 and Haste 2 |

**Effects** last a number of the carrier's turns. Burn (6% of max HP), Bleed (10%) and Regen (+8%) tick at the start of the carrier's turn. Stun skips its next action, and a fighter can't be stunned again right after. Weakened halves its damage, Exposed makes it take 35% more, Haste makes it 20% harder to hit.

Hits can crit (12%, 1.6x, ignores defense). A faster target dodges more often. After 12 turns both sides tire and every hit grows stronger, so no battle lasts forever.

On the board, selecting a piece opens an action panel in the top-right corner: click a highlighted square to move, or use one of the piece's two abilities instead: its **support ability** (button or E) or its **strike** (button or Q). An ability takes the whole turn; afterwards the support ability is unavailable for 3 of that side's turns and the strike for 4. Each can only be used when it would change something. Buffs and curses show over the piece and are used up by its next battle, whether it attacks or defends.

| Piece | Ability | Effect |
|---|---|---|
| Pawn | Shield Up | enters its next battle guarded (half damage until its own next turn) |
| Knight | Battle Cry | in its next battle, its first hit gets +60% |
| Bishop | Heal | allies on the 8 surrounding squares regain 25% of their max HP |
| Rook | Fortify | starts its next battle with Bulwark |
| Queen | Inspire | allies on the 8 surrounding squares get +60% on their next battle's first hit |
| King | Rest | heals 30% of its max HP |

Strikes hit enemy pieces on the board. Their damage never takes a piece below 1 HP, and their curses wait on the target until its next battle, where they start as Burn 3, Bleed 2, Exposed 2 or Weakened 2.

| Piece | Strike | Effect |
|---|---|---|
| Pawn | Pike Jab | enemies on its two capture squares: 6 damage and Bleed |
| Knight | Harass | enemies a knight's jump away: 4 damage and Exposed |
| Bishop | Smite | the first piece along each diagonal, if an enemy: 10 damage and Burn |
| Rook | Cannon | the first piece along each rank and file, if an enemy: 12 damage |
| Queen | Terror | enemies within 2 squares: Weakened |
| King | Condemn | adjacent enemies: 8 damage and Burn |

- If the attacker wins, the capture happens as normal. If it loses, the attacker is removed, the defender keeps its square and the turn passes.
- Damage persists: wounded pieces show an HP bar on the board. A pawn that promotes comes back at full HP.
- King hunt: check rules are off. You may leave your king attacked, and moving onto the enemy king starts a battle like any other capture. Checkmate and stalemate don't end the game; it ends when a king dies in battle (a king that loses while attacking dies too).
- The toggle applies from the next new game.
- The AI attacks an enemy king whenever it can, with its healthiest attacker. Otherwise it uses an ability only when it clearly helps (a bishop healing a neighbour below half HP, resting a king below half HP, or a strike worth at least 14, counting damage plus 6 per new curse; it picks the best one); its search plays ordinary chess and doesn't know about battles or buffs.
- Each duel ends with VICTORY or DEFEAT from your side against the AI, or the winning colour in hotseat. When a king falls (or on checkmate in a normal game), a VICTORY / DEFEAT screen shows battles won, abilities used and pieces lost per side, with Rematch and Menu buttons.
- Using an ability resets the repetition count, like a capture.

**Reinforcements.** When a battle starts, every friendly piece that attacks the contested square by chess rules joins its side as a reinforcement and gives one assist, usable once in that battle. Guards are counted with the attacker's own square emptied, so a piece lined up behind the attacker joins too; the two fighters don't count. Each side gets at most 2, the most valuable first (queen, rook, bishop, knight, pawn, king). An assist takes the fighter's turn. The supporters are listed under each fighter's HP and dim once used. Roguelike stages have no reinforcements.

| Supporter | Assist | Effect |
|---|---|---|
| Pawn | Pike Thrust | 0.8x hit that never misses and goes through guard |
| Knight | Flank | 1.0x hit, ignores defense, Bleed 1 |
| Bishop | Blessing | heal 20% of max HP |
| Rook | Covering Fire | the next hit the fighter takes is halved |
| Queen | Royal Order | 1.2x hit |
| King | King's Call | +30 Ultimate charge |

In a battle, choose a command with 1-4 (5 or U for the Ultimate, 6 and 7 for the assists), the arrow keys and Enter, or the mouse. The AI calls a Blessing or Covering Fire when hurt, King's Call when it fills the meter, and a hitting assist now and then. In battle the AI fires its Ultimate as soon as it is ready; an AI king saves it until it is hurt or debuffed.

## Animations

Every ability has its own animation in the arena (motion plus particles), statuses show light looping effects on their carrier, and Ultimates are short cinematics: the camera pushes in on the user, the screen dims with the Ultimate's name, and the last hit plays in slow motion with a screen shake. Board abilities play a matching effect on the board. All of it is cosmetic and never changes rules, dice or the online protocol. During a battle animation, press Space or click to fast-forward (x4) the events currently playing; the speed resets when the next command is awaited.
