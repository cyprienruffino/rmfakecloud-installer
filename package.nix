# rmfakecloud-installer: an AppLoad app that switches the tablet between
# reMarkable's cloud and an rmfakecloud server (rmfakecloud-installer.sh),
# with rmfakecloud-proxy (proxy.nix) in its backend folder.
#
# For reNix (https://github.com/cyprienruffino/reNix), which calls it with
# callPackage: mkAppLoadApp is reNix's builder of AppLoad apps, and src this
# repo. The result is the app's folder. reNix's remarkable.rmfakecloud
# installs it, with the proxy's config.
{ lib, mkAppLoadApp, src, callPackage, fetchFromGitHub, bash, openssl, coreutils, gnused, gnugrep, gawk, findutils, ... }:

let
  proxy = callPackage ./proxy.nix { };
  # appload.h, AppLoad's backend protocol
  xochitl-helpers = fetchFromGitHub {
    owner = "cyprienruffino";
    repo = "xochitl-helpers";
    rev = "66f0e1b39391c38788ea183a4c4359db2cc2ca84";
    hash = "sha256-SuO6PZZWUS+SDCvh/PdsCc7ZJQjPPEJrxzSxwsvda58=";
  };
in
mkAppLoadApp {
  pname = "rmfakecloud-installer";
  version = "0.1.0";
  inherit src;

  cmakeFlags = [
    "-DXOCHITL_HELPERS=${xochitl-helpers}"
    "-DSCRIPT_SHELL=${bash}/bin/bash"
    "-DRUNTIME_PATH=${lib.makeBinPath [ openssl coreutils gnused gnugrep gawk findutils ]}"
    "-DRMFAKECLOUD_PROXY=${lib.getExe proxy}"
  ];

  passthru = { inherit proxy; };
}
