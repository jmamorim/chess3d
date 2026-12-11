# chess3d

3D chess in C++17 + raylib 5.5, desktop and web (Emscripten → GitHub Pages). Modes: classic chess (hotseat / AI / online), battle mode, roguelike (in development). Architecture: `.devlog/architecture/overview.md`.

- Build: `cmake -B build && cmake --build build -j && ./build/chess3d`
- Test: `ctest --test-dir build` (desktop only; CI does not run tests)
- Web: `emcmake cmake -B build-web -DPLATFORM=Web && cmake --build build-web -j`
- Rules code (`chess`, `ai`, `battle`, `game`, `rogue/run`) builds into the raylib-free `chess` library. Keep raylib out of it, so tests stay headless.
- Online play is web-only: PeerJS/WebRTC, with no server (`docs/online.md`).

## devlog
This repo keeps a devlog in `.devlog/` — format: ~/Projects/devlog/docs/format.md.
- Log everything that fits a type, small or big. There is no size threshold:
  - a change made → `log`
  - a choice between options → `decision`
  - something you are unsure about before starting work → `question`
  - a shortcut taken knowingly → `debt`
  - an investigation → `spike`
  - something broken → `incident`
- Put the entry ID in the commit message: `(L-0012)`.
- When you are about to start work and are unsure about something, write a `question` with status `open` instead of guessing (add numbered `## Options` if there are obvious choices).
- When you need my decision, write a `decision` with status `open` and numbered options.
- After writing an open `decision` or `question`, wait for my answer in the background: start a background Monitor (or background Bash loop) on the file that exits when `status:` is no longer `open` or a new line appears under `## Notes`, then end your turn. When it fires, read the file and continue: act on `## Decision` / `## Answer`, or reply to my note with a note and wait again.
- Never edit an entry's sections other than appending to `## Notes`, unless I ask.
