# Verification: 1.1.8

**Released 30 November 2026.** 1.1.8 adds an experimental Venus refit to the Wardrobe tab and its advanced settings, and verifies Spouse Overhaul 0.6.1. Everything else is unchanged from 1.1.7: game support for Steam and the Epic Games Store, the rendering, frame generation and NVIDIA presentation code, body resources, the default outfit refits, Hexe Marie, the character packs and the Wardrobe SDK.

| File | SHA-256 |
| --- | --- |
| `HexAppeal.asi` | `bed514252cd814f53f84ad24eba442447397ae054607bf8740f79d0ca3401784` |
| `HexAppeal-1.1.8.zip` | `f00bc0945768ed6721b8781be003305a3bc4e0895b18b9a345d16adac4aa63a1` |

The character packs and `HexAppeal-Wardrobe-SDK-1.1.3.zip` are the 1.1.3 files. Their checksums are in the [1.1.3 record](VERIFICATION-1.1.3.md).

## Checked references

- **Game:** Crimson Desert 2.06.00, Steam build 26949954, and the Epic Games Store executable as in [1.1.6](VERIFICATION-1.1.6.md).
- **Spouse Overhaul 0.6.1** (junhx2), `SpouseOverhaul.asi` SHA-256 `86acd5fdc9898094689753c3c65f7173bc219d84b002d687ec45db46cecfd87b`.
- **Venus Body for Damiane 2.6** (Human and Elf), **DamiElf - 00 - Body - Stronger Thighs** and **DamiElf - 04 - Bladedancer Bikini and Elven Equipment 2.4.7.1** (Grudger), BlackWidow Venus 1.9.1, Wave Diver Bikini - Venus, Wanderer of Faith Leather Armor Venus 1.1 and the Damiane Armor Refit Pack for VENUS BODY for the refit checks.
- **Mod manager and dependencies:** unchanged from [1.1.5](VERIFICATION-1.1.5.md).

## What changed

- **Venus refit (experimental).** The refit is built into the plugin and runs on a background thread. It reads the installed meshes through DMM's load order (`config.json`, including per-file overrides) and the game's archives, and compares each worn piece with the installed Damiane bodies that share Venus's mesh layout. In snug areas where the bodies differ, the body a piece was made for is the one it keeps the same thickness over. The piece is moved from that body to Venus with a smoothed field, and only clipping it wasn't designed with is pushed out to half the skin gap. Results are written to `Hex Appeal - Venus Fits (local)` in DMM's mods folder; records of which refits were made, and with which settings, are kept in `%LOCALAPPDATA%\HexAppeal\Refit`, outside the mod folder.
- **Mesh handling** adapts CrimsonForge's PAC reading and writing (MIT, notice included). Only vertex positions, normals and tangents change; skinning, UVs, indices and every other byte are kept, folded triangles are settled, and each written mesh is read back and checked before it is saved.
- **Spouse Overhaul 0.6.1** is added to the verified versions. In play its Barber catalogue loaded; saved Barber changes and Combat Gear were not rechecked on 0.6.1.

## Offline checks

All **33 offline runtime checks** passed on the exact binary, including Windows FileVersion and ProductVersion 1.1.8, and **58 helper tests** passed.

The refit was checked with `outfit_refit_engine_tests.exe` against the development refit tool it was ported from:

- **Detection** on 26 meshes from 14 parts gave the same result as the development tool for every mesh: the five Bladedancer tops as made for the DamiElf body, and the Venus-made BlackWidow, Wave Diver and Venus Armor Refit Pack pieces, gloves, boots, shoulder pieces and cloaks as already fitting Venus.
- **Refit meshes** of the five Bladedancer tops matched the development tool's within 0.26 mm across every LOD, with identical layout, skinning and UV bytes. An independent fit test found no points inside the Venus body at rest (81 to 127 before), and the same small depths under HEX shaping as the development tool.
- **Settings and records:** a check with a different range reports refits made with other settings, refitting everything again records the new settings, and an old refit of a piece that now fits is removed.

The player ZIP holds 140 files with both body choices. Its game files are identical to 1.1.7.

## Live checks

These ran on Steam 2.06.00 with the full PD loadout (AMD RX 7900 XTX):

- **Test build `00736a57`**, which used the development refit tool the built-in refit was ported from: the refit worked and the Bladedancer bikini fitted on Lyselia.
- **The 1.1.8 binary `bed51425`**, on 30 November 2026:
  - The automatic outfit check ran on Lyselia's outfit (5 parts, 4 meshes) in 4 seconds.
  - **Refit outfit for VENUS** wrote the Bladedancer Classic Dress to `Hex Appeal - Venus Fits (local)` in 4 seconds, and the outfit was checked again. The mod folder held only `mod.json` and the mesh.
  - After the mod was enabled, mounted and the game restarted, the player confirmed the dress fits on Lyselia. Offline, the written mesh has no points inside the Venus body at rest (82 before).
  - Spouse Overhaul 0.6.1's Barber catalogue loaded with no version warning.

The item details list, the advanced settings and **Refit all again** were checked offline only.

## Limits

- The refit covers pieces on Damiane's skeleton and bodies that share Venus's mesh layout. Pieces on other skeletons, helmets and weapons are skipped. Meshes with other vertex layouts are left as they are.
- Rigid armour can bend slightly, cloth physics data is not changed, and strong shaping can still push a refit piece through.
- Naira, Two Reasons Body Physics and the [02] Vanilla option for the witches keep the limits listed in the [1.1.5 record](VERIFICATION-1.1.5.md).
