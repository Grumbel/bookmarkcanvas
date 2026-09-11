# TODO — Bookmark Canvas

Handoff document. Anyone (human or agent) should be able to continue from
this file + the repo alone.

## Tip

**Current tip: bookmarkcanvas-006-portal-wrapper** (shipped).

**Next bundle number: 007**.

Base: tip **005** @ `bb2ec65`.

## Status (2026-09-11) — portal app-ID + Qt wrapper

### Done
- [x] Move `.desktop` to `data/applications/bookmarkcanvas.desktop` so
      `XDG_DATA_DIRS=$SOURCE/data` matches the FreeDesktop applications layout
      (portal looks for `…/applications/<id>.desktop`)
- [x] CMake install path updated
- [x] Replace nested `postFixup wrapProgram` with `qtWrapperArgs` (let
      `wrapQtAppsHook` own a single wrapper; Chromium still on PATH)
- [x] Set `organizationDomain` alongside desktop file name

### Notes
- `qt.qpa.services: Failed to register with host portal … App info not found`
  is **cosmetic** when the package is not on the host’s XDG data path
  (`nix run` / `./result/bin/…` without profile install). Dev shell should
  improve once `data/applications/` is on `XDG_DATA_DIRS`.
- biltoo uses the same `data/*.desktop` + `XDG_DATA_DIRS=$SOURCE/data` pattern
  (desktop not under `applications/`); we prefer the standard layout here.

### Follow-ups (optional)
- [ ] REUSE / SPDX
- [ ] Wayland-native source-browser detection
- [ ] Icon theme checks

## Done log

### 006 — portal-wrapper
- applications/ desktop layout; qtWrapperArgs instead of nested wrapProgram.

### 005 — cmake-noise
- Silence unused CMAKE_C_COMPILER warnings.

### 004 — build-fixes
- CropMode header; About string fix.

### 003 — version-cli
- VERSION + --version/--help.

### 002 — about-store-test
- About, store test, save-on-close.

### 001 — icons-desktop-flake
- Icons, desktop, DATADIR, flake helpers.
