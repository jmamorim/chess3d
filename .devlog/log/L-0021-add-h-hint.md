---
id: L-0021
type: log
date: 2026-12-11T16:24
tags: [ui, ai]
links: [D-0029]
---
# Add the H hint

- App: `hintSearcher_` (its own Searcher, limits {64 plies, 1000 ms}) is started by H and stepped by kAiSliceMs each frame. `hintFor_` holds the record it was asked for, and the hint is cleared as soon as the record changes. Pressing H again hides it. `canHint()` allows only classic offline games on the player's turn.
- Board (src/render/board_view.cpp, `drawHint`): a pulsing ring on the target square, a disc on the piece's square and a trail of dots with a wave running toward the target, in the new shared colour `kHint`.
- HUD: "Looking for a hint..." and then "Hint: e2e4 (H to hide)" on the bottom line. The help line and the README controls table list H.
- No new test: the logic is in App, which has no tests (B-0014). The search itself is covered by tests/ai.cpp.

## Notes
- 2026-12-11 16:24 · Changed `hintFor_` to an optional: the start position encodes to "", which the empty-string sentinel would have read as "no hint".
