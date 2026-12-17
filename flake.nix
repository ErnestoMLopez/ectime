{
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";

  outputs =
    { self, nixpkgs }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
    in
    {
      devShells.x86_64-linux.default = pkgs.mkShell {
        packages = with pkgs; [
          pkg-config
          direnv
          gcc
          gnumake
          cmake
          gtest
          gcovr
          llvmPackages_23.clang-tools
          bear
          doxygen
          graphviz
        ];
      };

      devShells.x86_64-linux.ci = pkgs.mkShell {
        packages = with pkgs; [
          gcc
          gnumake
          cmake
          gtest
          gcovr
          doxygen
          graphviz
        ];
      };
    };
}
