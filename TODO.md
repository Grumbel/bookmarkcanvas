# TODO — Bookmark Canvas

Handoff document. Anyone (human or agent) should be able to continue from
this file + the repo alone.

## Tip

**Current tip: bookmarkcanvas-001-icons-desktop-flake** (in progress → ship as bundle).

**Next bundle number: 002**.

Base before this tip: upstream `master` @ `b63c0fc` (“Add classic menu and toolbar”).

## Status (2026-09-11) — icons, desktop, flake helpers, menu/toolbar

### Done
- [x] `AGENTS.md` — project intent, build, architecture, policies
- [x] `TODO.md` — this file
- [x] Toolbar/menu rework:
  - Icons on all File/Edit/View actions via `Icons::action` (theme → bundled SVG)
  - Toolbar: icon-only, 22px; adds **Save** and **Delete**; crop modes keep icons
  - Tooltips / status tips on actions
  - Window + application icon
- [x] SVG action icons under `data/icons/actions/`
- [x] App icon `data/icons/hicolor/scalable/apps/bookmarkcanvas.svg`
- [x] `data/bookmarkcanvas.desktop`
- [x] CMake install of binary, desktop file, hicolor app icon, action SVGs
- [x] `BOOKMARKCANVAS_DATADIR` compile definition + runtime discovery in `Icons.cpp`
- [x] `nix flake check` (`checks.default` / `checks.bookmarkcanvas`)
- [x] `nix develop` helpers: `bookmarkcanvas-configure|build|run|run-gdb` (biltoo-style)
- [x] README Nix section updated

### Verification notes (no local Qt6/nix in the agent sandbox)
- Code paths reviewed; **binary not executed** in this environment (no Qt6/nix).
- Suggest on a real machine: `nix flake check` and `nix develop -c bookmarkcanvas-run`.
- Residual risks:
  - Theme vs bundled SVG preference depends on whether `fromTheme` returns
    non-empty sizes; minimal themes should fall through to SVGs.
  - `note` is not a standard FreeDesktop name; bundled `note.svg` is the
    intended artwork.
  - Auto-save on every geometry/edit path remains; no explicit `closeEvent`
    save (pre-existing). Thumbnail generator still needs Chromium on `PATH`.

### Follow-ups (optional, not in this tip)
- [ ] About dialog / Help menu
- [ ] REUSE / SPDX if the project is relicensed or standardized
- [ ] Unit/smoke test for `BookmarkStore` JSON round-trip under `nix flake check`
- [ ] Wayland-native source-browser detection (currently X11 XDND only)

## Done log

### 001 — icons-desktop-flake
- Continuity docs, icons, desktop, DATADIR, flake check + run scripts, toolbar polish.
