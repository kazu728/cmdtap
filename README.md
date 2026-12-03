# cmdtap

Tap the left Command key to switch macOS to alphanumeric input, and the right
Command key to switch to Japanese input. Command still works as a modifier.

cmdtap is a small background program for Apple silicon Macs. It watches the
keyboard without changing or delaying what you type, and sends the JIS Eisu or
Kana key when a Command key is tapped on its own.

## What counts as a tap

The rule follows `to_if_alone` of Karabiner-Elements 16.0.0.

- A Command key is tapped when it is released within a second and no key,
  other modifier or mouse button went down, and the wheel did not move, while
  it was held.
- Modifiers that were already held when it went down do not matter.
- When both Command keys overlap, the one pressed later is the tap.

The key is sent without modifiers, so the overlap case switches the input
source. Karabiner-Elements sends it with the first Command key still applied,
which macOS ignores.

## Install

With Nix and Home Manager, add the flake as an input and enable the service.
Do not make its `nixpkgs` follow yours: see [Updating](#updating).

```nix
{
  inputs.cmdtap.url = "github:kazu728/cmdtap/v0.0.1";

  # In the Home Manager configuration:
  #   imports = [ cmdtap.homeManagerModules.default ];
  #   services.cmdtap.enable = true;
}
```

Then allow `cmdtap` under Privacy & Security in System Settings, in both
Input Monitoring and Accessibility. Until both are allowed, cmdtap exits and
launchd starts it again every 30 seconds or so; the reason is written to
`~/Library/Logs/cmdtap.log`.

## Updating

macOS ties the two permissions to the exact binary, because cmdtap is signed
without a certificate. The build is therefore pinned: the same commit of this
repository always produces the same binary at the same store path, whatever
version of nixpkgs the rest of your configuration uses.

A release that changes `src`, `package.nix` or the pinned nixpkgs produces a
different binary, and the permissions have to be removed and allowed again.
Other changes do not. To find out before switching, compare the store paths:

```sh
nix build github:kazu728/cmdtap/v0.0.1 --no-link --print-out-paths
nix build github:kazu728/cmdtap/v0.0.2 --no-link --print-out-paths
```

## Development

```sh
nix flake check                                   # build, tests, sanitizers, clang-format, clang-tidy
nix develop -c clang-format -i src/*.c src/*.h    # format
nix build && ./result/Applications/cmdtap.app/Contents/MacOS/cmdtap --dry-run
```

`--dry-run` prints `left` or `right` for each tap instead of sending a key. Run
from a terminal, it uses the terminal's permissions.

## License

MIT
