{
  description = "Simple C Dev environment";

  inputs = {
    nixpkgs.url = "https://channels.nixos.org/nixos-26.11/nixexprs.tar.zst";
  };

  outputs =
    { nixpkgs, ... }:
    {
      devShells = builtins.mapAttrs (system: pkgs: {
        default = pkgs.mkShell {
          packages = with pkgs; [
            # C Toolchain
            gcc
            binutils
            gnumake
            gdb
            compiledb

            # Static Analysis & Formatting
            llvmPackages_22.clang-tools
            cppcheck
            valgrind
          ];

          shellHook = ''
            echo "Simple C Development Environment"
            echo "=================================="
            echo "Toolchain: GCC $(gcc --version | head -n1 | awk '{print $NF}')"
            echo "Make:      $(make --version | head -n1)"
            echo ""
            echo "Run 'make help' for available targets"
          '';

        };
      }) nixpkgs.legacyPackages;
    };
}
