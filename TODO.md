# TODO — Bookmark Canvas

Handoff document. Anyone (human or agent) should be able to continue from
this file + the repo alone.

## Tip

**Current tip: bookmarkcanvas-004-build-fixes** (shipped).

**Next bundle number: 005**.

Base: tip **003** @ `6b2ace4`.

## Status (2026-09-11) — build fixes from nix build

### Done
- [x] Extract `CropMode` to `src/CropMode.h` so `BookmarkStore` / `store_roundtrip`
      no longer pull `QGraphicsObject` (Widgets) via `BookmarkItem.h`
- [x] Fix About dialog `QStringLiteral` URL quotes (`href=\"…\"`) that broke
      the `operator""https` compile error

### Follow-ups (optional)
- [ ] REUSE / SPDX if standardized
- [ ] Wayland-native source-browser detection
- [ ] Confirm icon fallbacks on a minimal icon theme
- [ ] Optional: `bookmarkcanvas --version` under flake check

## Done log

### 004 — build-fixes
- CropMode header split; About string literal fix.

### 003 — version-cli
- VERSION + version.h, cmake/flake git versioning, --version/--help.

### 002 — about-store-test
- About, save-on-close, store path API, CTest, flake ctest.

### 001 — icons-desktop-flake
- Continuity docs, icons, desktop, DATADIR, flake helpers, toolbar.
