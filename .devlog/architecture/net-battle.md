---
order: 20
---
# net-battle: web-only online play and battle mode

## Purpose
Two linked features of the C++17/raylib chess game. (1) Serverless online play, available in the WASM build only, over WebRTC through PeerJS. (2) "Battle mode", where every capture becomes a turn-based duel. Online play carries battle commands too, so the two are coupled through a replayable text record.

## Layers
- **JS transport**: `web/net.js` is the `Module.chessNet` object (host/join/leave/send/peek/take, URL hash and localStorage helpers). `web/shell.html:14` loads PeerJS 1.5.4 from unpkg with SRI. CMake pre-js injects net.js (`CMakeLists.txt:39`).
- **C++ bridge**: `src/net/net.cpp` calls JS through one `EM_JS jsCall` dispatcher (`net.cpp:10`). Strings come back through a caller buffer that is retried at a bigger size. `net.hpp` is the API. The desktop branch (`net.cpp:78+`) stubs the net calls but implements `load/save` as files under XDG or APPDATA.
- **Protocol**: `src/net/online.cpp` holds App members. `sendTurn`, `commit`, `saveRoom` and `adopt` handle sending and saving. `onSync`, `onTurn` and `onCmd` handle receiving. `pollNet` (`online.cpp:199`) drains the queue. Wire format and saved format are documented in `docs/online.md`. `battle_scene.cpp:242` also sends `cmd` directly.
- **Rules**: `src/battle/battle.{hpp,cpp}` have no raylib dependency. `Battle::act(Command)` returns a `vector<Event>`. `aiChoice` uses a separate RNG stream. Reinforcements (D-0030): `Game::guards` picks up to `kAssistSlots` guards per side from `Position::attackers`, and `Battle::reinforce` fills the fighters' assist slots (commands `Assist1`/`Assist2`, record digits 5 and 6). `Unit`, `useAbility` and `abilityUseful` cover board abilities and strikes.
- **Scene and FX**: `battle_scene.cpp` handles open/finish, the event queue and timing, input, drawing, and the remote-command queue (`BattleScene::remote`, `app.hpp:~131`). `battle_fx.cpp` handles per-ability poses and particles. It is cosmetic only, per its header comment.
- **Tests**: `tests/battle.cpp` for rules, `tests/game.cpp` for record replay.

## Data flow
```mermaid
sequenceDiagram
  participant A as Host App
  participant J as net.js (PeerJS)
  participant B as Guest App
  A->>J: host(chess3d-CODE)
  B->>J: connect(chess3d-CODE)
  J-->>A: @connected
  J-->>B: @connected
  A->>B: sync side flag record
  B->>A: sync - flag record
  A->>B: turn ply token (capture = e4d5:)
  A->>B: cmd ply k c (per battle command)
```
Every state is the record string: `Game::encode()` joins move, ability (`e2!0`) and battle (`e4d5:0142`) tokens. Both peers replay it. Dice are deterministic: `seedFromCode(room)` (FNV-1a, `game.cpp:26`) mixed with the ply by `battleSeed` (`game.cpp:32`). Each browser stores `chess3d:<CODE>` as `<host|guest> <w|b|-> <B|-> <tokens>`. `openRoom` replays it on reload.

## Battle flow
`Game::pending_` holds a `Battle`. `openBattle` creates a `BattleScene` (`battle_scene.cpp:30`). `updateBattle` runs the intro, then plays queued events. Then, depending on whose turn it is, it takes an AI command, a remote command, or local input. After a local choice it sends `cmd`. Confirming the outro calls `finishBattle`, which applies the result to the board.

## Validation
Peers are validated rather than trusted. `onTurn` checks ply, side to move, token shape and legality. `onCmd` checks the command index `k` and looks ahead on a copy of the battle. `onSync` replays with `side`, so the sender may only add its own actions.

## Testing
ctest covers rules and record replay, in headless executables, desktop only (`CMakeLists.txt:43+`). Nothing exercises `net.js`, `onSync/onTurn/onCmd`, `extendsRecord`, or scene and FX.
