{
  lib,
  llvmPackages_23,
  rcodesign,
}:

llvmPackages_23.stdenv.mkDerivation {
  # No version here or in Info.plist: either would change the store path or the
  # signature, and with it the permissions, for a release that leaves the code
  # alone. The Git tag is the version.
  name = "cmdtap";

  # A path inside the flake changes with every commit to the repository. This
  # one depends only on the contents of src, so that a commit which leaves src
  # alone also leaves the binary and its store path alone.
  src = builtins.path {
    path = ./src;
    name = "cmdtap-src";
  };

  nativeBuildInputs = [ rcodesign ];
  doCheck = true;

  cflags = [
    "-std=c23"
    "-O2"
    "-Werror"
    "-Wall"
    "-Wextra"
    "-Wpedantic"
    "-Wconversion"
    "-Wimplicit-fallthrough"
    "-Wmissing-prototypes"
    "-Wshadow"
    "-Wvla"
    "-Wwrite-strings"
  ];

  buildPhase = ''
    $CC $cflags -framework ApplicationServices -o cmdtap main.c detector.c
  '';

  checkPhase = ''
    $CC $cflags -o detector_test detector_test.c detector.c
    ./detector_test
  '';

  installPhase = ''
    app=$out/Applications/cmdtap.app/Contents
    install -Dm755 cmdtap $app/MacOS/cmdtap
    install -Dm644 Info.plist $app/Info.plist
  '';

  # Signing comes after strip. The runtime flag makes the OS refuse libraries
  # injected through DYLD_INSERT_LIBRARIES.
  postFixup = ''
    rcodesign sign --code-signature-flags runtime $out/Applications/cmdtap.app
  '';

  meta = {
    description = "Tap left or right Command to switch the macOS input source";
    homepage = "https://github.com/kazu728/cmdtap";
    license = lib.licenses.mit;
    platforms = [ "aarch64-darwin" ];
  };
}
