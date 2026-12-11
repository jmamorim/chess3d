---
order: 30
---
# Roguelike run mode, rendering, HUD and app loop

## Purpose
A roguelike run wraps the existing battle-mode chess game (docs/roguelike.md:5). The run adds stages, gold, a shop, items and relics. The rules half is pure data and headless-testable. The screen half is `App` members that route between menu, deploy, stage, shop and summary.

## Layers
- **Run rules** (`src/rogue/run.hpp`, `run.cpp`). No raylib. It is part of the `chess` static lib (CMakeLists.txt:21).
  - `Run` (run.hpp:66) holds stage, gold, owned pieces, stash, relics, rng, stats and the current `Shop`.
  - `modsFor` (run.cpp:204) turns an item plus relics into `battle::Mods`. `enemyMods` (run.cpp:178) does the item-only part for wave pieces.
  - `stagePosition` (run.cpp:244) builds the battle `Position` and `Units`: the player is White on its squares, the wave is Black.
  - `makeWave` (run.cpp:399) buys enemies from a budget of 3+2n and upgrades pawns once the board is full.
  - `onStageCleared` (run.cpp:470) pays gold, applies heals, bumps the stage and rolls the next shop.
  - `applyStageResult` (run.cpp:495) copies HP, promotions and deaths back onto the run.
  - The save format is whitespace-separated ints (run.cpp:522). `Reader` bounds-checks every field. `deserialize` leaves its output untouched on failure.
- **Screens** (`src/rogue/rogue_screens.cpp`). These are `App` members.
  - `startRun`, `continueRun`, `enterDeploy`, `enterShop` and `startStage` handle transitions.
  - `watchStage` and `resolveStage` detect a finished stage, apply the result, save and call `endRun`.
  - Deploy, shop and summary draw and hit-test through `RogueHit` lists (`deployHits`, `shopHits`). Blockers sit in the list so they win hit-tests, and `hitAt` returns the first match.
- **App loop** (`src/app/app.cpp`).
  - `App::update` (app.cpp:270) is a precedence ladder:
    1. `watchStage` runs for a stage even under the menu.
    2. If `menuOpen_`, `updateMenu` handles input.
    3. If `onRogueScreen()`, `updateRogueScreen` handles it.
    4. If `battle_` is set, `updateBattle` handles it.
    5. Otherwise normal board play.
  - A stage is an ordinary `game_` with `rogue()` set. The end-screen button `kRogueNext` goes to the shop or the summary (app.cpp:336).
  - `draw()` branches the same way (app.cpp:391).
- **Render** (`src/render/`).
  - `shaders.hpp`: one two-light Blinn-Phong shader in GLSL 330 and GLSL 100 variants via macros.
  - `pieces.cpp`: procedural lathe meshes plus boxes, so there are no assets.
  - `board_view.cpp`: `squareColor` has a Deploy branch that tints ranks 1-2 and 7-8 (line 90).
  - `fx.cpp`: a cosmetic particle, ring, beam and projectile system. It keeps its own xorshift rng, so it never touches the game's dice.
- **HUD** (`src/ui/hud.cpp`): menu (`menuButtons` adds Roguelike and Continue run, line 35), end screen (`endButtons` has a rogue case, line 103), `drawHud`, which calls `drawRogueHud` for stages, and `gameStats`, which has a rogue branch.

## Flow
```mermaid
flowchart LR
  Menu -->|Roguelike| Deploy
  Menu -->|Continue run| Shop
  Menu -->|Continue run| Deploy
  Deploy -->|Start stage| Stage
  Stage -->|win| Shop
  Stage -->|lose| Summary
  Shop -->|Continue| Deploy
  Summary --> Menu
```
- Saves are written at run start and at Shop Continue (phase "deploy"). They are also written when a stage is cleared (phase "shop"). Loss clears the save and updates the best run (rogue_screens.cpp:244).
- The wave is rolled after the deploy save, so resuming re-rolls the identical wave (comment at rogue_screens.cpp:124).
- Stage dice use a seed derived from `rng.state ^ stage` without advancing the run rng (rogue_screens.cpp:194).

## Persistence
`net::load` and `net::save` back it. They use localStorage on web and a file on desktop. The keys are `chess3d:rogue` and `chess3d:rogue-best`.

## Testing
`tests/roguelike.cpp` is a headless executable (CMakeLists.txt:62). It covers economy, shop, deploy rules, waves (budget, squares, elite items, king and queen gating), healing and the save format. Nothing automated covers `rogue_screens.cpp`, `app.cpp`, `hud.cpp` or `src/render/*`.
