# ACNH local play fix: Switch 2 Edition with Switch 1

Lets *Animal Crossing: New Horizons - Switch 2 Edition* and the Switch 1 version find each other in local play.
Tested with version 3.0.3 on both consoles, in both directions: finding the island, flying there and back.

## Cause

The Switch 2 Edition opens local lobbies for 12 players. The Switch 1 version only searches for lobbies with up to 8,
so it never shows an island opened on the Switch 2. Game ID and network version are the same on both.

The fix changes two values in the Switch 2 Edition from 12 to 8. The Switch 1 needs no change.

| Offset in `main` (text) | Original | Fixed |
| --- | --- | --- |
| `0x1DDBFE0` | `mov w9, #12` | `mov w9, #8` |
| `0x788D98` | `movk x10, #12, lsl #32` | `movk x10, #8, lsl #32` |

## Install (Switch 2 only)

**Game started through SeedSwap:** kaiHEN does not apply IPS patches to SeedSwap's `exefs.nsp`, so the file itself has
to be patched. An already modified `main` (for example with a 60 fps patch) works too.

1. Run `python3 patch.py main main_fixed` with your own `main` file.
2. Copy the result to `sdmc:/kaihen/contents/04006f8002326000/exefs/main`.
3. Start the game normally from the HOME menu, not with R held.

**Native game files:** copy the file from `ips/` to `sdmc:/kaihen/exefs_patches/acnh_local_play/` (this way is untested).

To undo it, put your original `main` back or delete the IPS file.

## Notes

- With the fix, lobbies are limited to 8 players, also between two Switch 2 consoles.
- Only for version 3.0.3, build ID `66053DDDA16A4631BBDBDA7286BA7D72`.
- Do not use the same save on both consoles; back up both saves first.
- `check-tool/` is a small homebrew app that lists the local lobbies in range and writes a log. Build it with
  devkitPro and libounce.
- This repository contains no game files.

## Credits

Created with help from AI (Claude) to speed up development.
