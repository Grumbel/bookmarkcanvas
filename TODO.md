# TODO — Bookmark Canvas

Handoff document. Anyone (human or agent) should be able to continue from
this file + the repo alone.

## Tip

**Current tip: bookmarkcanvas-003-version-cli** (shipped).

**Next bundle number: 004**.

Base: tip **002** @ `cc0065d`.

## Status (2026-09-11) — VERSION file, version.h, --version/--help

### Done
- [x] `VERSION` file (`0.1.0-dev`)
- [x] Generated `version.h` from `src/version.h.in` (`BOOKMARKCANVAS_VERSION_STRING`)
- [x] CMake: biltoo-style version resolution
  - Packaging: `-DPROJECT_VERSION_FULL=…` from flake
  - Dev: `VERSION` + `rev-list --count` + short hash when `-dev`
  - `CMAKE_CONFIGURE_DEPENDS` on VERSION / `.git/HEAD` / index
- [x] Flake reads `VERSION` and builds `0.1.0-dev.N+gHASH` for packages
- [x] `QCommandLineParser` with `--version` and `--help`
- [x] About dialog uses `QApplication::applicationVersion()`

### Follow-ups (optional)
- [ ] REUSE / SPDX if standardized
- [ ] Wayland-native source-browser detection (currently X11 XDND only)
- [ ] Confirm icon fallbacks on a minimal icon theme
- [ ] Optional: run `bookmarkcanvas --version` under `nix flake check` once a
      non-GUI smoke path is trusted in CI

### Verification notes
- Sandbox has no Qt6/nix; not executed here.
- Expect: `bookmarkcanvas --version` → `bookmarkcanvas 0.1.0-dev.N+g…`

## Done log

### 003 — version-cli
- VERSION + generated version.h, cmake/flake git versioning, --version/--help.

### 002 — about-store-test
- About dialog, save-on-close, path-based store API, CTest round-trip, flake ctest.

### 001 — icons-desktop-flake
- Continuity docs, icons, desktop, DATADIR, flake helpers, toolbar polish.
