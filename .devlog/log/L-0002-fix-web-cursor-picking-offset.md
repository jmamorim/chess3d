---
id: L-0002
type: log
date: 2026-11-13T10:22
branch: main
tags: [bugfix, web, input]
commits: [80cc736]
---
# Fix web cursor picking offset

src/main.cpp +28/-1. Adds an Emscripten-only EM_JS pointer tracker that stores pointer position as a fraction of the canvas, and a cursorPosition() helper used for the GetScreenToWorldRay call. Code comment (src/main.cpp, new block after the emscripten includes) says emscripten GLFW can report the cursor in CSS pixels while raylib uses canvas pixels (HiDPI, browser zoom), which offsets picking. Native path keeps GetMousePosition().

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from commit 80cc736.
