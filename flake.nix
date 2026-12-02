{
  description = "Tap left or right Command to switch the macOS input source";

  # Pinned to a commit rather than a branch: a different compiler would change
  # the binary, and macOS ties the Input Monitoring and Accessibility grants to
  # the binary. LLVM 23 is prebuilt at this commit.
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/e126e9e73c335158ff8279ac14d5f4afec153716";

  outputs =
    { nixpkgs, ... }:
    let
      system = "aarch64-darwin";
      pkgs = nixpkgs.legacyPackages.${system};
      cmdtap = pkgs.callPackage ./package.nix { };
    in
    {
      packages.${system}.default = cmdtap;

      homeManagerModules.default = import ./home-manager.nix cmdtap;

      checks.${system} = {
        package = cmdtap;
        source = pkgs.callPackage ./checks.nix { inherit cmdtap; };
      };

      devShells.${system}.default = pkgs.mkShell {
        packages = [ pkgs.llvmPackages_23.clang-tools ];
      };
    };
}
