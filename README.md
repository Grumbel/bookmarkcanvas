# Bookmark Canvas

An "endless canvas" bookmark manager for Linux (Qt6/C++). Drag links from
your browser onto the canvas; they turn into freely movable, resizable
thumbnail cards. Double-click a card to reopen it — in the same browser it
was dragged from, when that can be detected.

## Features

- **Infinite canvas** — pan with middle-mouse-drag, zoom with the scroll
  wheel, huge (200000×200000) scene.
- **Drag & drop** bookmarks from Firefox, Chrome, Chromium, Brave, Edge, etc.
  Handles `text/x-moz-url`, `text/uri-list`, and plain-text URL drags.
- **Thumbnails** generated via a headless Chromium-family browser:
  ```
  brave-browser --headless=new --disable-gpu --window-size=1280,960 \
      --screenshot=thumbnail.png https://example.com
  ```
  It tries the browser the link came from first, then falls back through a
  list of common Chromium-based browsers found in `PATH`.
- **Per-card display mode**: right-click a card to switch between a
  **4:3 center-crop** and the **full captured page** (letterboxed). A
  toolbar toggle sets the default for newly added bookmarks.
- **Standard menu bar & toolbar**:
  - **File** — New Note (`Ctrl+N`), Save Now (`Ctrl+S`), Quit (`Ctrl+Q`)
  - **Edit** — Select All (`Ctrl+A`), Delete Selected (`Del`)
  - **View** — Zoom In (`Ctrl++`), Zoom Out (`Ctrl+-`), Actual Size/100%
    (`Ctrl+0`), Zoom to Fit All (`Ctrl+9`), Zoom to Selection (`Ctrl+8`),
    plus the default new-bookmark display mode (4:3 crop / full page)
  - The toolbar mirrors the most-used actions (New Note, the zoom tools,
    display-mode toggle) as one-click buttons; "Delete Selected" and
    "Zoom to Selection" automatically enable/disable based on whether
    anything is currently selected.
- **Sticky notes**: right-click empty canvas space → **Add sticky note**.
  Double-click a note to edit its text inline (click away or press `Esc` to
  finish); right-click a note to change its color or remove it. Notes are
  movable and resizable exactly like bookmark cards.
- **Two independent resize handles on notes**: the handle in the
  bottom-**right** corner resizes the note's box (same as bookmark cards);
  a separate handle in the bottom-**left** corner (marked with a small "a"
  / large "A") resizes just the *text* — drag it down to grow the font,
  up to shrink it, without changing the note's box size.
- **Move & resize**: drag a card/note anywhere; drag the small handle in its
  bottom-right corner to resize.
- **Reopen in the source browser**: while a link is being dragged, an X11
  XDND `XdndEnter` event exposes the XID of the source window. Bookmark
  Canvas reads that window's `WM_CLASS` to guess which browser it came
  from (e.g. `brave-browser`, `firefox`, `google-chrome`) and stores that
  alongside the bookmark. Double-clicking later launches that exact
  browser binary with the URL; if it can't be resolved, it falls back to
  your system's default URL handler (`xdg-open`/`QDesktopServices`).
- **Persistence**: bookmarks (URL, title, source browser, display mode,
  position, size, thumbnail path) are saved as JSON to
  `~/.local/share/bookmarkcanvas/canvas.json`; thumbnails are cached in
  `~/.local/share/bookmarkcanvas/thumbnails/`.

## Caveats

- Source-browser detection relies on X11's XDND protocol and reading
  `WM_CLASS` via `xcb`. It only works under X11 (including XWayland
  sessions where the browser is an X11 client); on native Wayland toolkits
  it silently degrades to "unknown source", and double-click falls back to
  the system default browser.
- Thumbnail generation requires at least one Chromium-family browser
  (Chrome, Chromium, Brave, Edge, Vivaldi, ...) to be installed and on
  `PATH`, since Firefox's headless mode doesn't support `--screenshot`.
  The Nix package bundles Chromium for this purpose automatically.

## Building

### With Nix

```sh
nix build .
./result/bin/bookmarkcanvas
```

Or run directly without installing:

```sh
nix run .
```

`nix flake check` builds the package (same derivation as `nix build`).

A dev shell with all dependencies (Qt6, cmake, ninja, xcb/X11, Chromium, gdb)
and out-of-tree helpers:

```sh
nix develop
bookmarkcanvas-configure   # cmake -S . -B $BOOKMARKCANVAS_BUILD_DIR -G Ninja
bookmarkcanvas-build       # incremental build
bookmarkcanvas-run         # build + run
bookmarkcanvas-run-gdb     # build + gdb --args
```

Default build directory is `/tmp/bookmarkcanvas-build` (override with
`BOOKMARKCANVAS_BUILD_DIR`). Helpers are real PATH scripts, so
`nix develop -c bookmarkcanvas-run` works. The shell sets `XDG_DATA_DIRS`
and `BOOKMARKCANVAS_DATADIR` so in-tree icons resolve without install.

### With plain CMake (Debian/Ubuntu)

```sh
sudo apt install cmake build-essential qt6-base-dev libxcb1-dev libx11-dev pkg-config
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/bookmarkcanvas
```

## Controls

| Action                          | Input                                   |
|----------------------------------|------------------------------------------|
| Add bookmark                     | Drag a link/tab from a browser onto the canvas |
| Add sticky note                  | Right-click empty canvas → Add sticky note |
| Edit a note                      | Double-click it (or right-click → Edit text) |
| Reopen bookmark                  | Double-click a card                      |
| Move a card/note                 | Left-drag it                             |
| Resize a card/note                | Left-drag the handle in its bottom-right corner |
| Resize just a note's text        | Left-drag the "a/A" handle in its bottom-left corner |
| Change display mode / remove bookmark | Right-click a bookmark card         |
| Change color / remove note       | Right-click a note                       |
| Pan canvas                       | Middle-mouse-drag                        |
| Zoom canvas (freeform)            | Scroll wheel                             |
| Zoom in / out (stepped)          | `Ctrl++` / `Ctrl+-` (or View menu / toolbar) |
| Zoom to actual size (100%)       | `Ctrl+0`                                 |
| Zoom to fit everything            | `Ctrl+9`                                 |
| Zoom to fit selection             | `Ctrl+8` (enabled once something's selected) |
| Select all                       | `Ctrl+A`                                 |
| Delete selected card(s)/note(s)  | `Delete` / `Backspace`                   |
| New note (at view center)        | `Ctrl+N`                                 |
| Save now                         | `Ctrl+S`                                 |
| Show version                      | CLI: `bookmarkcanvas --version`          |
| Show help                         | CLI: `bookmarkcanvas --help`             |
