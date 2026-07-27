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
      in
      {
        packages.default = pkgs.stdenv.mkDerivation {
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
            pkgs.xorg.libxcb
            pkgs.xorg.libX11
          ];

          cmakeFlags = [
            "-DCMAKE_BUILD_TYPE=Release"
          ];

          # Ship a couple of headless-capable browsers alongside the app so
          # thumbnail generation and "reopen link" both work out of the box
          # even if the user's own browser isn't a Chromium derivative.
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

        apps.default = flake-utils.lib.mkApp {
          drv = self.packages.${system}.default;
        };

        devShells.default = pkgs.mkShell {
          packages = [
            pkgs.cmake
            pkgs.pkg-config
            pkgs.qt6.qtbase
            pkgs.qt6.qttools
            pkgs.xorg.libxcb
            pkgs.xorg.libX11
            pkgs.chromium
            pkgs.gdb
          ];

          # So `cmake --build` finds Qt tooling (moc, uic, ...) in a dev shell.
          shellHook = ''
            export QT_QPA_PLATFORM_PLUGIN_PATH="${pkgs.qt6.qtbase}/lib/qt-6/plugins/platforms"
          '';
        };
      });
}
