# Agent notes for Bookmark Canvas

Guidance for humans and automated agents working on this codebase.

## Project intent

Bookmark Canvas is an **endless-canvas bookmark manager** for Linux (Qt6/C++).
Users drag links from browsers onto a large scene; each becomes a movable,
resizable thumbnail card. Sticky notes share the same canvas. Double-click
reopens a bookmark in the source browser when XDND/WM_CLASS detection works.

It is **not** a general browser, web archive, or full personal knowledge base.
Keep the surface small: canvas + cards + notes + local JSON persistence.

See [TODO.md](TODO.md) for the roadmap and open work.
Latest agent handoff: **TODO.md → bookmarkcanvas-006-portal-wrapper**.
Next bundle number: **007** (after shipping 006).

## Build & run

- Primary build system: **Nix flake** + CMake + **Qt 6**.
  - `nix develop` – deps + helper scripts on `PATH`
  - In the shell: `bookmarkcanvas-configure`, `bookmarkcanvas-build`,
    `bookmarkcanvas-run`, `bookmarkcanvas-run-gdb`
    (out-of-tree default: `/tmp/bookmarkcanvas-build`, override with
    `BOOKMARKCANVAS_BUILD_DIR`)
  - Also: `nix develop -c bookmarkcanvas-run` (helpers are real PATH scripts)
  - `nix build` / `nix run` – packaged binary (Chromium on `PATH` for thumbnails)
  - `nix flake check` – builds the package + CTest
- Version: root `VERSION` file; dev builds append `.N+gHASH` (same as biltoo).
  Packaged builds pass `-DPROJECT_VERSION_FULL` from the flake. CLI:
  `bookmarkcanvas --version` / `--help`.
- Plain CMake (Debian/Ubuntu): see [README.md](README.md).

Installed layout uses `DATADIR` (CMake `BOOKMARKCANVAS_DATADIR`) for icons
and the `.desktop` file under the usual FreeDesktop paths.

## Coding conventions

- C++17, Qt6, CMake.
- Prefer clear ownership comments (`// not owned`) over clever smart-pointer
  webs for QObject trees.
- No SPDX headers in this tree yet (project is MIT per `flake.nix` / packaging
  meta). Keep license consistent with existing packaging unless the maintainer
  relicenses.
- Prefer small, task-focused commits. Author:
  `Ingo Ruhnke <grumbel@gmail.com>` with trailer
  `Co-authored-by: Grok <grok@x.ai>` on agent commits.
- Deliver work as **git bundles** only (see session rules): full stack from
  the agreed base through the new tip; never delta-only.

## Architecture (short)

| Piece | Role |
|-------|------|
| `MainWindow` | Menu bar, toolbar, status bar; owns `CanvasView` + `BrowserSource` |
| `CanvasView` | Infinite `QGraphicsScene`, DnD, zoom/pan, item lifecycle, save/load |
| `BookmarkItem` | Thumbnail card, crop mode, resize handle |
| `NoteItem` | Sticky note, text edit, box + font resize handles |
| `ThumbnailGenerator` | Queued headless Chromium `--screenshot` jobs |
| `BrowserSource` | X11 XDND source window → `WM_CLASS` → browser command |
| `BookmarkStore` | JSON under `AppDataLocation` + thumbnail cache dir |

## Environment notes

- Thumbnail generation needs a Chromium-family binary (`chromium`,
  `brave-browser`, …) on `PATH`. The Nix package prefixes Chromium.
- Source-browser detection is **X11 / XWayland** only (`xcb`).
- Dev shell sets `XDG_DATA_DIRS` to the source `data/` tree so hicolor app
  icons resolve without install.

## Policies

- Do not remove features without explicit request.
- Fix root causes; no paper-over workarounds.
- Document plans and outcomes in **TODO.md** so another agent can continue
  from the repo alone.
- Bundle naming: `bookmarkcanvas-NNN-short-slug.bundle`, continuous NNN,
  never reuse a number.
