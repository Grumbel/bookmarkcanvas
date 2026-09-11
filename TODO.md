# TODO — Bookmark Canvas

Handoff document. Anyone (human or agent) should be able to continue from
this file + the repo alone.

## Tip

**Current tip: bookmarkcanvas-007-shellhook-docs** (shipped).

**Next bundle number: 008**.

Base: tip **006** @ `516c72e`.

## Status (2026-09-11) — biltoo-aligned dev shellHook comments

### Done
- [x] Expand `shellHook` comments to match biltoo’s pattern (SOURCE, XDG_DATA_DIRS
      for icons + applications, QT_PLUGIN_PATH for unwrapped binary, build dir)
- [x] Keep `data/applications/bookmarkcanvas.desktop` (portal looks under
      `applications/`; biltoo still uses `data/*.desktop` flat — we prefer the
      standard FDO subdir under the same XDG_DATA_DIRS=$SOURCE/data trick)

### Notes
- Unwrapped `bookmarkcanvas-run` never gets `wrapQtAppsHook`; the shellHook is
  the intended workaround (same as biltoo).
- Packaged `nix build` uses `wrapQtAppsHook` + `qtWrapperArgs` (Chromium PATH).

### Follow-ups (optional)
- [ ] REUSE / SPDX
- [ ] Wayland-native source-browser detection
- [ ] Icon theme checks

## Done log

### 007 — shellhook-docs
- Biltoo-style shellHook documentation; portal path via applications/.

### 006 — portal-wrapper
- applications/ desktop; qtWrapperArgs.

### 005 — cmake-noise
- Unused CMAKE_C_* warnings.

### 004 — build-fixes
- CropMode; About QStringLiteral.

### 003 — version-cli
- VERSION + --version/--help.

### 002 — about-store-test
- About, store test, save-on-close.

### 001 — icons-desktop-flake
- Icons, desktop, DATADIR, flake helpers.
