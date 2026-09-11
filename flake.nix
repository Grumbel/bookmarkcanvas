{
  description = "Bookmark Canvas - an endless-canvas Qt/C++ bookmark manager";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = import nixpkgs { inherit system; };

        versionBase = nixpkgs.lib.strings.removeSuffix "\n" (builtins.readFile ./VERSION);
        gitRev = "${self.shortRev or self.dirtyShortRev or "dirty"}";
        isDev = nixpkgs.lib.strings.hasInfix "-dev" versionBase;
        version =
          if isDev then
            "${versionBase}.${toString (self.revCount or 0)}+g${gitRev}"
          else
            versionBase;

        bookmarkcanvas = pkgs.stdenv.mkDerivation {
          pname = "bookmarkcanvas";
          inherit version;

          src = self;

          nativeBuildInputs = [
            pkgs.cmake
            pkgs.pkg-config
            pkgs.qt6.wrapQtAppsHook
          ];

          buildInputs = [
            pkgs.qt6.qtbase
            pkgs.qt6.qtsvg
            pkgs.xorg.libxcb
            pkgs.xorg.libX11
          ];

          cmakeFlags = [
            "-DCMAKE_BUILD_TYPE=Release"
            "-DBOOKMARKCANVAS_DATADIR=${placeholder "out"}/share/bookmarkcanvas"
            "-DPROJECT_VERSION_FULL=${version}"
          ];

          doCheck = true;
          checkPhase = ''
            runHook preCheck
            ctest --output-on-failure
            runHook postCheck
          '';

          # wrapQtAppsHook owns the wrapper. Prefer qtWrapperArgs over a
          # second wrapProgram in postFixup (nested wrappers confuse Qt setup).
          # Chromium on PATH for headless thumbnail generation.
          qtWrapperArgs = [
            "--prefix PATH : ${pkgs.lib.makeBinPath [ pkgs.chromium ]}"
          ];

          meta = with pkgs.lib; {
            description = "Endless-canvas Qt bookmark manager with drag & drop thumbnails";
            license = licenses.mit;
            platforms = platforms.linux;
            mainProgram = "bookmarkcanvas";
          };
        };

        # Qt plugin path for unwrapped out-of-tree builds (dev shell).
        qtPluginRoot = pkg:
          let
            libOut = pkgs.lib.getLib pkg;
            prefix = pkg.qtPluginPrefix or "lib/qt-6/plugins";
          in
          "${libOut}/${prefix}";
        qtPluginPath = pkgs.lib.concatStringsSep ":" [
          (qtPluginRoot pkgs.qt6.qtbase)
          (qtPluginRoot pkgs.qt6.qtsvg)
        ];

        devPreamble = ''
          set -euo pipefail
          if [ -z "''${BOOKMARKCANVAS_SOURCE:-}" ]; then
            echo "$0: BOOKMARKCANVAS_SOURCE is not set (enter the shell with: nix develop)" >&2
            exit 1
          fi
          BOOKMARKCANVAS_BUILD_DIR="''${BOOKMARKCANVAS_BUILD_DIR:-/tmp/bookmarkcanvas-build}"
        '';

        bookmarkcanvasConfigure = pkgs.writeShellScriptBin "bookmarkcanvas-configure" (
          devPreamble
          + ''
            cmake -S "$BOOKMARKCANVAS_SOURCE" -B "$BOOKMARKCANVAS_BUILD_DIR" -G Ninja \
              -DCMAKE_BUILD_TYPE="''${CMAKE_BUILD_TYPE:-Debug}" \
              -DBOOKMARKCANVAS_DATADIR="$BOOKMARKCANVAS_SOURCE/data"
          ''
        );

        bookmarkcanvasBuild = pkgs.writeShellScriptBin "bookmarkcanvas-build" (
          devPreamble
          + ''
            if [ ! -f "$BOOKMARKCANVAS_BUILD_DIR/build.ninja" ] && [ ! -f "$BOOKMARKCANVAS_BUILD_DIR/Makefile" ]; then
              bookmarkcanvas-configure || exit 1
            fi
            cmake --build "$BOOKMARKCANVAS_BUILD_DIR" "$@"
          ''
        );

        bookmarkcanvasRun = pkgs.writeShellScriptBin "bookmarkcanvas-run" (
          devPreamble
          + ''
            bookmarkcanvas-build || exit 1
            if [ ! -x "$BOOKMARKCANVAS_BUILD_DIR/bookmarkcanvas" ]; then
              echo "bookmarkcanvas-run: $BOOKMARKCANVAS_BUILD_DIR/bookmarkcanvas missing after build" >&2
              exit 1
            fi
            "$BOOKMARKCANVAS_BUILD_DIR/bookmarkcanvas" "$@"
          ''
        );

        bookmarkcanvasRunGdb = pkgs.writeShellScriptBin "bookmarkcanvas-run-gdb" (
          devPreamble
          + ''
            bookmarkcanvas-build || exit 1
            if [ ! -x "$BOOKMARKCANVAS_BUILD_DIR/bookmarkcanvas" ]; then
              echo "bookmarkcanvas-run-gdb: binary missing after build" >&2
              exit 1
            fi
            if ! command -v gdb >/dev/null 2>&1; then
              echo "bookmarkcanvas-run-gdb: gdb not found (should be in the nix develop shell)" >&2
              exit 1
            fi
            gdb --args "$BOOKMARKCANVAS_BUILD_DIR/bookmarkcanvas" "$@"
          ''
        );
      in
      {
        packages.default = bookmarkcanvas;
        packages.bookmarkcanvas = bookmarkcanvas;

        apps.default = flake-utils.lib.mkApp {
          drv = bookmarkcanvas;
        };

        checks.default = bookmarkcanvas;
        checks.bookmarkcanvas = bookmarkcanvas;

        devShells.default = pkgs.mkShell {
          inputsFrom = [ bookmarkcanvas ];
          packages = (with pkgs; [
            cmake
            ninja
            pkg-config
            gdb
            qt6.qttools
            chromium
          ]) ++ [
            bookmarkcanvasConfigure
            bookmarkcanvasBuild
            bookmarkcanvasRun
            bookmarkcanvasRunGdb
          ];
          CMAKE_BUILD_TYPE = "Debug";
          shellHook = ''
            # Source tree (stable even if someone cds away before bookmarkcanvas-run).
            export BOOKMARKCANVAS_SOURCE="$PWD"

            # FreeDesktop search paths: icons at data/icons/hicolor/..., desktop at
            # data/applications/bookmarkcanvas.desktop → datadir = $SOURCE/data.
            # (Same biltoo-style workaround for the unwrapped out-of-tree binary.)
            export XDG_DATA_DIRS="$BOOKMARKCANVAS_SOURCE/data''${XDG_DATA_DIRS:+:$XDG_DATA_DIRS}"

            # Unwrapped binary does not get wrapQtAppsHook. Point Qt at
            # iconengines (svg) + platforms from the same Qt the package uses.
            export QT_PLUGIN_PATH="${qtPluginPath}''${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"

            # Out-of-tree build dir (override with BOOKMARKCANVAS_BUILD_DIR=...).
            export BOOKMARKCANVAS_BUILD_DIR="''${BOOKMARKCANVAS_BUILD_DIR:-/tmp/bookmarkcanvas-build}"
            # Icons.cpp / CMake BOOKMARKCANVAS_DATADIR for in-tree data layout.
            export BOOKMARKCANVAS_DATADIR="$BOOKMARKCANVAS_SOURCE/data"

            # Chromium for thumbnail generation during local runs.
            export PATH="${pkgs.chromium}/bin''${PATH:+:$PATH}"

            echo "bookmarkcanvas dev shell (CMAKE_BUILD_TYPE=''${CMAKE_BUILD_TYPE:-Debug})"
            echo "  build dir: $BOOKMARKCANVAS_BUILD_DIR"
            echo "  bookmarkcanvas-configure   # cmake -S . -B \$BOOKMARKCANVAS_BUILD_DIR -G Ninja"
            echo "  version: cmake reads VERSION + .git (About / --version → 0.1.0-dev.N+gHASH)"
            echo "  bookmarkcanvas-build       # incremental cmake --build"
            echo "  bookmarkcanvas-run [args]  # build + run out-of-tree binary"
            echo "  bookmarkcanvas-run-gdb [args]  # build + gdb --args"
            echo "  nix build          # package (wrapQtAppsHook + qtWrapperArgs)"
            echo "  nix flake check / nix run"
            echo "  also: nix develop -c bookmarkcanvas-run   # helpers are on PATH"
          '';
        };
      });
}
