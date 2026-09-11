# TODO — Bookmark Canvas

Handoff document. Anyone (human or agent) should be able to continue from
this file + the repo alone.

## Tip

**Current tip: bookmarkcanvas-005-cmake-noise** (shipped).

**Next bundle number: 006**.

Base: tip **004** @ `8ecf702`.

## Status (2026-09-11) — silence Nix CMake unused-variable warnings

### Done
- [x] Acknowledge `CMAKE_C_COMPILER` / `CMAKE_EXPORT_NO_PACKAGE_REGISTRY` in
      CMakeLists (C++-only project; Nix cmake hook still injects them)

### Follow-ups (optional)
- [ ] REUSE / SPDX if standardized
- [ ] Wayland-native source-browser detection
- [ ] Confirm icon fallbacks on a minimal icon theme

## Done log

### 005 — cmake-noise
- Silence unused CMAKE_C_COMPILER / CMAKE_EXPORT_NO_PACKAGE_REGISTRY warnings.

### 004 — build-fixes
- CropMode header; About QStringLiteral fix.

### 003 — version-cli
- VERSION + version.h, --version/--help.

### 002 — about-store-test
- About, save-on-close, store API, CTest.

### 001 — icons-desktop-flake
- Continuity, icons, desktop, DATADIR, flake helpers.
