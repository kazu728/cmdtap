# cmdtap

Tap the left Command key to switch macOS to alphanumeric input, and the right
Command key to switch to Japanese input. Command still works as a modifier.
Apple silicon only.

## Install

In `flake.nix`:

```nix
inputs.cmdtap.url = "github:kazu728/cmdtap";
```

In the Home Manager configuration:

```nix
imports = [ inputs.cmdtap.homeManagerModules.default ];
services.cmdtap.enable = true;
```

Then allow `cmdtap` under Privacy & Security in System Settings, in both Input
Monitoring and Accessibility. Errors go to `~/Library/Logs/cmdtap.log`.

macOS ties the permissions to the exact binary, so do not make the flake's
`nixpkgs` follow yours. Allow `cmdtap` again after an update that changes it.

## Development

```sh
nix flake check
nix develop -c clang-format -i {src,test}/*.[ch]
nix build && ./result/Applications/cmdtap.app/Contents/MacOS/cmdtap --dry-run  # print taps only
```

## License

MIT
