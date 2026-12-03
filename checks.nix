{
  llvmPackages_23,
  cmdtap,
}:

# Kept out of the package so that building it needs neither the lint tools nor
# a sanitizer runtime that works on the builder's version of macOS.
llvmPackages_23.stdenv.mkDerivation {
  name = "cmdtap-source-checks";
  src = ./.;

  nativeBuildInputs = [ llvmPackages_23.clang-tools ];
  inherit (cmdtap) cflags;

  buildPhase = ''
    $CC $cflags -fsanitize=address,undefined -fno-sanitize-recover=all \
      -o detector_test test/detector_test.c src/detector.c
    ./detector_test
    clang-format --dry-run -Werror {src,test}/*.[ch]
    clang-tidy --warnings-as-errors='*' {src,test}/*.c -- $cflags
  '';

  installPhase = ''
    touch $out
  '';
}
