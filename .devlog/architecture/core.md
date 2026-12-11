---
order: 10
---
# chess3d core: rules, AI, game state, build, CI, tests

The core is a raylib-free C++17 static library `chess` (CMakeLists.txt:22) holding the rules engine, the AI, battle rules, the game record and roguelike run code. The raylib app (`src/app`, `render`, `ui`, `net`) links on top of it (CMakeLists.txt:31-35). This doc covers chess, ai, game, main, build, CI and the four core tests. Battle, rogue, render and net were not read.

## Rules engine: src/chess/chess.{hpp,cpp}
- `Position` (chess.hpp:43) is a value type: `std::array<int8_t,64>` with signed pieces (+white, -black), side, castling bits, ep square, plus two roguelike flags `noCheck` and `earlyPromoWhite`.
- `pseudoMoves` (chess.cpp:164) generates moves. `legalMoves` (:286) filters by `apply(m).inCheck(side)`. `pseudoLegalMoves` (:280) is for battle mode: it may walk into check and capture kings.
- `attacked` (:129) looks outward from the square. Castling checks king, transit squares and rights (:232-243). `noCheck` skips castling and check entirely.
- `key()` (:309) is the FIDE 9.2 repetition key. It counts the ep square only if an ep capture is legal.
- UCI text: `toUci` (:296) and `parseUci` (:303), which matches against `legalMoves`.

## AI: src/ai/ai.{hpp,cpp}
- `Searcher` is alpha-beta with quiescence, killer moves, MVV-LVA ordering, check extension, and iterative deepening. It runs on an explicit `Frame` stack (ai.hpp:38), not recursion, so `step(sliceMs)` can yield between frames. The WASM build is single-threaded.
- `evaluate` (ai.cpp:191) uses material plus Simplified Evaluation Function PSTs. The king tables are blended by non-pawn material.
- Easier levels use `SearchLimits.marginCp` (ai.hpp:18): the root alpha is kept `margin` below the best, and `pickWithinMargin` (ai.cpp:376) samples a near-best move. A mate is always played.
- Repetition: `path_` holds the game history hashes plus the current line, and one earlier occurrence scores 0 (ai.cpp:390).
- Roguelike: kings are worth 400 with no PST. Positions with no moves are treated as a pass.

## Game state: src/game/game.{hpp,cpp}
- `Game` wraps `Position` and adds history, per-square battle `Units`, a pending `Battle`, a roguelike stage and `status`.
- Every turn is a token string: UCI, `e4d5:<cmds>` for a battle, `e2!0` for an ability, `--` for a pass, `=` for a claimed draw. `encode()` and `replay(tokens, from, side)` (game.cpp:508) rebuild the same state. `side` stops a peer's record from moving our pieces.
- `refresh()` (:216) recomputes legal moves, status, and the repetition count (an ability resets the count). Rogue mode has its own branch with forced passes and a deadlock rule.
- `undo()` restores from parallel history vectors.

## Build and entry
- `main.cpp`: window setup, then `emscripten_set_main_loop(frame)` on web or a `SetTargetFPS(144)` loop on desktop.
- raylib 5.5 comes in via FetchContent (CMakeLists.txt:12-17). The web build uses `-sUSE_GLFW=3`, `-sALLOW_MEMORY_GROWTH=1`, `--shell-file web/shell.html` and `--pre-js web/net.js` (:42-47), and outputs `index.html`.
- `.github/workflows/pages.yml`: on push to main, setup-emsdk, `emcmake cmake`, copy index.{html,js,wasm}, then deploy Pages.

## Data flow
```mermaid
graph LR
  App[App / main loop] --> Game
  Game --> Chess[chess::Position]
  Game --> Battle[battle::Battle]
  App --> Searcher
  Searcher --> Chess
  Game -- encode/replay --> Net[net/online]
```

## Tests (desktop only, CMake `add_test`)
- `perft` (5 published positions; depth 4 on the start position, 3 on the others), `rules` (key, UCI, pseudo-legal moves, field promotion), `ai` (symmetry, mate in 1, margin behaviour, time budget, stage kings), `game` (replay round trips, undo, seeds, rogue), plus `battle` and `roguelike`.
- `tests/check.hpp` provides a global `failures` counter and `expect()`. `perft.cpp` does not use it.
