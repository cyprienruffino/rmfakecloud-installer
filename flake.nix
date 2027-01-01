{
  # The dev shell, with the cross compiler for the tablet, and
  # rmfakecloud-proxy for the tablet (static): building a release
  # (.github/workflows/release.yml), or the app by hand (README)
  inputs.remarkable-sdk.url = "github:cyprienruffino/reNix-devtools";
  inputs.nixpkgs.follows = "remarkable-sdk/nixpkgs";

  outputs = { remarkable-sdk, nixpkgs, ... }:
    let
      proxyFor = pkgs: pkgs.callPackage ./proxy.nix { };
    in
    {
      devShells = remarkable-sdk.devShells;
      packages = {
        x86_64-linux.proxy = proxyFor nixpkgs.legacyPackages.x86_64-linux.pkgsCross.aarch64-multiplatform;
        aarch64-linux.proxy = proxyFor nixpkgs.legacyPackages.aarch64-linux;
      };
    };
}
