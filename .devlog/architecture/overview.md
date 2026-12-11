---
order: 1
---
# Overview

chess3d is a 3D chess game in C++17 with raylib 5.5. It builds for the desktop and for the web (Emscripten, deployed to GitHub Pages). It has three modes:

- **Classic chess:** hotseat, against the AI (Easy, Medium or Hard), or online (web build only).
- **Battle mode:** a capture starts a turn-based fight between the two pieces (docs/battle-mode.md). It can also be played online.
- **Roguelike:** a run of stages with gold, a shop, relics and items, saved between sessions (docs/roguelike.md). Still in development.

## Two build targets (CMakeLists.txt:19-31)

| Target | Sources | raylib |
|---|---|---|
| `chess` (static lib) | chess, ai, battle, game, rogue/run | no, so tests run headless |
| `chess3d` (executable) | main, app, render/*, ui/hud, battle_scene, battle_fx, net/*, rogue_screens | yes |

```mermaid
graph TD
  subgraph lib ["chess lib (no raylib)"]
    chess[chess/ rules]
    ai[ai/ search]
    battle[battle/ rules]
    game[game/ turn record]
    run[rogue/run]
  end
  subgraph exe ["chess3d exe (raylib)"]
    main --> app[app/ loop + routing]
    app --> render[render/ pieces, board, fx]
    app --> hud[ui/hud]
    app --> bscene[battle_scene + battle_fx]
    app --> rscreens[rogue_screens]
    app --> net[net/ online]
  end
  net --> js[web/net.js PeerJS]
  game --> chess
  game --> battle
  ai --> chess
  run --> battle
  run --> chess
  app --> game
  app --> ai
```

## Area docs

- [core](core.md): rules, AI, game record, build, CI, tests
- [net-battle](net-battle.md): online play and battle mode
- [rogue-render-ui](rogue-render-ui.md): roguelike, rendering, HUD and the app loop

## Tests

`ctest --test-dir build` runs perft, rules, ai, battle, game and roguelike tests (tests/*.cpp, desktop only). CI builds and deploys the web build without running the tests (B-0001).
