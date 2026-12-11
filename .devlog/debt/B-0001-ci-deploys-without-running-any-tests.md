---
id: B-0001
type: debt
status: open
date: 2026-12-07T10:15
branch: main
tags: [core]
---
# CI deploys without running any tests

## Shortcut
pages.yml only builds with emscripten and deploys. The tests are never built or run in CI, and the web branch of CMake skips them.

Evidence: .github/workflows/pages.yml:18-30; CMakeLists.txt:49-60

## Why
A rules or replay regression can ship to Pages.

## Payoff plan
Add a native job that runs `cmake -B build && ctest` and make the deploy job depend on it.

## Notes
- 2026-12-07 10:15 · Backfilled by Claude from the code, docs and git history.
