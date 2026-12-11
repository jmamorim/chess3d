---
id: I-0001
type: incident
status: resolved
date: 2026-11-13T10:22
branch: main
tags: [bugfix]
commits: [80cc736]
links: [L-0002]
---
# Web cursor picking offset

## Impact
On the web build, the hovered square was computed from GetMousePosition(), which the code comment says can be in CSS pixels while raylib uses canvas pixels (HiDPI, browser zoom), so picking was offset.

## Timeline
- 2026-11-13 10:22 · fixed in 80cc736

## Root cause
Scale mismatch between emscripten GLFW cursor coordinates and raylib canvas coordinates, per the comment in src/main.cpp (added in 80cc736).

## Fix
Added an EM_JS pointer tracker storing pointer position as a fraction of the canvas, and cursorPosition() used by the ray cast; native build unchanged.

## Follow-ups
—

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
