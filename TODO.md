# TODO — Bookmark Canvas

Handoff document. Anyone (human or agent) should be able to continue from
this file + the repo alone.

## Tip

**Current tip: bookmarkcanvas-002-about-store-test** (shipped).

**Next bundle number: 003**.

Base: tip **001** @ `0df9233`.

## Status (2026-09-11) — About, save-on-close, store API + smoke test

### Done
- [x] Help → About dialog (version, description, license, source link)
- [x] `MainWindow::closeEvent` saves the canvas before quit
- [x] `BookmarkStore::loadFromFile` / `saveToFile` path API
- [x] Optional `BOOKMARKCANVAS_DATA_DIR` env override for data root
- [x] `tests/store_roundtrip` CTest (modern + legacy JSON array format)
- [x] Flake package `doCheck` / `ctest` so `nix flake check` runs the smoke test
- [x] `BOOKMARKCANVAS_VERSION` compile define + `QApplication::setApplicationVersion`

### Follow-ups (optional)
- [ ] REUSE / SPDX if standardized
- [ ] Wayland-native source-browser detection (currently X11 XDND only)
- [ ] `bookmarkcanvas --help` / `--version` CLI flags
- [ ] Confirm icon fallbacks on a minimal icon theme (Adwaita/Breeze/none)

### Verification notes
- Sandbox still has no Qt6/nix; tests not executed here.
- On a real machine: `nix flake check` should build and run `store_roundtrip`.

## Done log

### 002 — about-store-test
- About dialog, save-on-close, path-based store API, CTest round-trip, flake check runs ctest.

### 001 — icons-desktop-flake
- Continuity docs, icons, desktop, DATADIR, flake check + run scripts, toolbar polish.
