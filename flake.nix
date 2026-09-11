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

        bookmarkcanvas = pkgs.stdenv.mkDerivation {
          pname = "bookmarkcanvas";
          version = "0.1.0";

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
          ];

          doCheck = true;
          checkPhase = ''
            runHook preCheck
            ctest --output-on-failure
            runHook postCheck
          '';

          # Headless Chromium for thumbnail generation / reopen fallbacks.
          postFixup = ''
            wrapProgram $out/bin/bookmarkcanvas \
              --prefix PATH : ${pkgs.lib.makeBinPath [ pkgs.chromium ]}
          '';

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
            # No exec: keep an interactive shell after the app exits when typed by hand.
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

        # `nix flake check` builds the package.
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
            export BOOKMARKCANVAS_SOURCE="$PWD"

            # FreeDesktop theme search: layout is data/icons/hicolor/... so
            # datadir = $BOOKMARKCANVAS_SOURCE/data.
            export XDG_DATA_DIRS="$BOOKMARKCANVAS_SOURCE/data''${XDG_DATA_DIRS:+:$XDG_DATA_DIRS}"

            # Unwrapped binary needs SVG icon engine + platform plugins.
            export QT_PLUGIN_PATH="${qtPluginPath}''${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"

            export BOOKMARKCANVAS_BUILD_DIR="''${BOOKMARKCANVAS_BUILD_DIR:-/tmp/bookmarkcanvas-build}"
            # Match CMake BOOKMARKCANVAS_DATADIR for the in-tree data layout.
            export BOOKMARKCANVAS_DATADIR="$BOOKMARKCANVAS_SOURCE/data"

            # Chromium for thumbnail generation during local runs.
            export PATH="${pkgs.chromium}/bin''${PATH:+:$PATH}"

            echo "bookmarkcanvas dev shell (CMAKE_BUILD_TYPE=''${CMAKE_BUILD_TYPE:-Debug})"
            echo "  build dir: $BOOKMARKCANVAS_BUILD_DIR"
            echo "  bookmarkcanvas-configure   # cmake -S . -B \$BOOKMARKCANVAS_BUILD_DIR -G Ninja"
            echo "  bookmarkcanvas-build       # incremental cmake --build"
            echo "  bookmarkcanvas-run [args]  # build + run out-of-tree binary"
            echo "  bookmarkcanvas-run-gdb [args]  # build + gdb --args"
            echo "  nix build / nix flake check / nix run"
            echo "  also: nix develop -c bookmarkcanvas-run"
          '';
        };
      });
}
