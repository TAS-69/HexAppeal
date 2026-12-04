# Verification: 1.2.0

**Released 4 December 2026.** 1.2.0 hands each character's shape to Two Reasons - Ultimate Full-body Physics Remake before physics on Crimson Desert 2.06. It verifies Instant Surgery Remake 1.0.2 and Body Physics Remake 1.0.2, and shows newer plugin versions as Compatible once they pass Hex Appeal's live checks. The Venus refit now finds deeply nested outfit mods and notices updated pieces. Saved outfits now reach characters missing from the game's loaded-character list. The drawing, frame generation, NVIDIA presentation and hook code is byte-identical to 1.1.9. Body resources, the default outfit refits, the character packs and the Wardrobe SDK are unchanged.

| File | SHA-256 |
| --- | --- |
| `HexAppeal.asi` | `f0b6f370d5b80feba39a38f4ad680accd20ce790d7f15dd06c2e9495c39cf397` |
| `HexAppeal-1.2.0.zip` | `91a3f653ca2ad58c8c9d00879c575194b4b058ed46e1b8422f20a694991609b3` |

The character packs and `HexAppeal-Wardrobe-SDK-1.1.3.zip` are the 1.1.3 files. Their checksums are in the [1.1.3 record](VERIFICATION-1.1.3.md).

## Checked references

- **[Two Reasons - Ultimate Full-body Physics Remake](https://www.nexusmods.com/crimsondesert/mods/4679)** by Kendoins:
  - 1.0.2: `BodyPhysics.asi` SHA-256 `83cc68ce7984c81f37345e9f2c2f7f126f9e3290fa0e40a4a0870a81399f6f30`. The Sexualized, Realistic and Exaggerated downloads ship this same file and differ only in `BodyPhysics.ini`.
  - 1.0.1: `a9d393cf35bc7698a756a25433a26338c3aca16263380311584d7b76805932e3`.
- **Instant Surgery - Ultimate Body Editor Remake 1.0.2** by Kendoins: `InstantSurgery.asi` SHA-256 `76cd53464b3fea89addc45312029de4d42c1c3155b20c1e3c17f2a8c85ebda45`. Remake 1.0.1 and Instant Surgery 0.9.6 are as in the [1.1.9 record](VERIFICATION-1.1.9.md).
- **DMM 5.5.0** with DmmRuntime 1.4.1: `DmmRuntime.asi` SHA-256 `9fd83cb6aa81d0e3d62f3f5fe4083f8574ac5de33a6bf00c3877251a644c1ccc`.
- **DamiElf 2.5**, the Bladedancer and Voiddancer outfit sets, for the Venus refit.
- Crimson Desert 2.06.01 and Venus Body for Damiane 2.7 as in the [1.1.9 record](VERIFICATION-1.1.9.md).

## What changed

- **Body Physics handoff on 2.06.** On 2.06 Hex Appeal attaches to the game's animation upload itself and wrote each shape into the pose buffer. Two Reasons checks that buffer against the game's animation before it simulates, so it skipped every character Hex Appeal shaped. 1.2.0 hands the shape over through Instant Surgery's pose export instead, which Two Reasons calls before physics. This is the handoff Hex Appeal used before 2.06, with three changes for 2.06:
  - The export is watched from startup, and the handoff starts only once Two Reasons calls it. The original Two Reasons Body Physics 1.0.7 stops at startup on 2.06, so with it Hex Appeal keeps writing shapes itself.
  - Two Reasons calls the export after the upload Hex Appeal checks, so its receipt is compared with the animation Hex Appeal saw one upload earlier. Its own "editor pose applied" answer is not asked on 2.06: it matches a record Two Reasons writes after Hex Appeal's check. The receipt confirms that Two Reasons received this exact shape version for this skeleton; Two Reasons copies the result into the pose buffer before it simulates.
  - A character Two Reasons doesn't take within 5 seconds keeps Hex Appeal's own shape write. The log names it.
- **Two Reasons Body Physics Remake 1.0.2.** Its upload relay and its calls to Instant Surgery's pose export match 1.0.1.
- **Instant Surgery Remake 1.0.2.** Compared with 1.0.1, only its character-identity function changed: it fills 112 bytes instead of 108 and moves the name field. Hex Appeal passed a 108-byte buffer, so 1.2.0 passes a larger one and reads the fields only on Instant Surgery 0.9.6's checked layout. On Remake builds Hex Appeal uses the game's own character records, which it checks first anyway. Five other functions moved by 0x30 to 0x40 bytes and are found by signature as before. Shaping results matched 0.9.6 for 2,378 shapes on isolated copies.
- **Compatible state for newer versions.** A plugin version not on Hex Appeal's checked list showed **Unverified** with a warning even when everything worked. Now Instant Surgery (original or Remake) shows **Compatible** once its shaping functions are found and pass the neutral-shape self-check. Two Reasons Body Physics shows **Compatible** once it has taken a selected shape through the handoff. Until then, or if a check fails, the row shows **Unverified** as before, and a failed interface check still blocks the affected feature.
- **Venus refit and long paths.** DMM keeps mods under the game folder. DamiElf 2.5 nests its outfit sets one folder deeper. On the test PC, 1,301 files under the mods folder have paths of 260 characters or more, 1,172 of them in Dusk and Dawn. The refit's folder scan stopped at the first such path, so later pieces showed "Not found in the game or your mods". It now scans and reads with Windows' extended-length paths.
- **Venus refit and updated pieces.** Each new refit records a checksum of its original piece. When the installed original differs, **Outfit details** shows "Refit installed, made from an earlier version of this piece". A piece that now fits Venus while an older refit is still installed shows "Fits Venus now; an older refit is still installed". The summary counts each case separately. The button reads **Refit again with current settings**, or **Remove older refits** when that is all there is to do. A refit run removes the refits of pieces that now fit and replaces the others. Refits made by 1.1.8 or 1.1.9 have no checksum, so they can't show the earlier-version state.
- **DMM runtime 1.4.1** is listed as checked. Before, skin tone used it after Hex Appeal's live instruction check, with a log note. When Hex Appeal checks an unlisted runtime, two listed runtimes with the same layout no longer count as a conflict.
- **Characters missing from the loaded-character list.** Wardrobe found characters through the game's loaded-actor list. Some characters the game draws, such as hired workers in a player's log, are missing from it most of the time, so their saved outfits only applied when **[HA] Wardrobe** was opened on them. Wardrobe now also uses the characters the renderer reports and the game animates, and updates those within the outfit update range. The log says once per character when one is missing from the list.
- Instant Surgery Remake 1.0.2 and Two Reasons Body Physics Remake 1.0.1 and 1.0.2 are verified versions.

## Offline checks

All **37 offline runtime checks** passed on the exact binary, including Windows FileVersion and ProductVersion 1.2.0, and **58 helper tests** passed. Four of the checks run on Instant Surgery Remake: the interface addresses and menu export of 1.0.1 and of 1.0.2, and the signature probe on a changed copy of each.

A separate run of the refit engine on the installed game and mod files found all 16 Bladedancer and Voiddancer pieces of DamiElf 2.5 and fitted them to Venus. On copies of the local refit folder it removed the refit of a piece that now fits, recorded a checksum for a new refit, and reported "made from an earlier version" once that original changed.

The player ZIP holds 140 files with both body choices. Its game files are identical to 1.1.9.

## Live checks

These ran on Steam 2.06.01 with Venus Body for Damiane 2.7 (Elf), [01] VENUS, DMM 5.5.0 and the PD loadout (AMD RX 7900 XTX).

With Instant Surgery Remake 1.0.2 and Body Physics Remake 1.0.2, on 4 December:

- **The released binary**, with the Sexualized preset. The log showed "Two Reasons Body Physics took … 's shape before physics" for Lyselia, and Instant Surgery Remake 1.0.2 installed its upload editor with physicsChain=1. Two Reasons logged no pose mismatches, worker errors or mesh failures, and Hex Appeal logged no warnings. **Settings → Dependencies & paths** showed Crimson Desert, Instant Surgery, Venus Body for Damiane, Hex's Hentai Preset, Two Reasons Body Physics and Character Creator as Verified, and every feature check as Ready. The Wardrobe tab showed the Venus refit state described below.
- **Each Body Physics preset.** Sexualized ran with test build `116ccadb`, Realistic with test build `3e19f054` and Exaggerated with release candidate `b6932694`. Each time:
  - the log showed "Two Reasons Body Physics took … 's shape before physics";
  - Instant Surgery Remake 1.0.2 installed its upload editor with physicsChain=1;
  - Two Reasons loaded that preset's settings and logged no pose mismatches, worker errors or mesh failures while it simulated the shaped characters;
  - Hex Appeal logged no warnings, and every feature check was Ready.

  The Sexualized run covered Lyselia, and Maegu and Woosa summoned through Dusk and Dawn.
- **Compatible state.** Test build `3e19f054` is 1.2.0 without Instant Surgery Remake 1.0.2 and Body Physics Remake 1.0.2 on its checked list. Settings showed "Instant Surgery / Compatible" and "Two Reasons Body Physics / Compatible", with no warning marks.
- **Venus refit.** Lyselia wears DamiElf 2.5's Bladedancer set. Builds without the long-path fix reported its top, `cd_phw_00_ub_00_2027_index03`, as not found. It now showed its DamiElf source and "Fits Venus now; an older refit is still installed". The summary read "1 piece(s) now fit Venus, so their older refit is no longer needed", and the button read **Remove older refits**. The removal itself was checked offline on a copy, because in game it changes the local refit mod. The Voiddancer pieces were checked offline only.

Earlier, with Instant Surgery Remake 1.0.1 and Body Physics Remake 1.0.1:

- **Body Physics Remake without Hex Appeal:** Two Reasons simulated with no pose mismatches. With the 1.1.9 code (test build `e4496342`) it stopped simulating Lyselia once her shape applied, counting about 55 pose mismatches a second.
- **Test build `3b6f23f1` with Body Physics Remake 1.0.1:** the log showed "Two Reasons Body Physics took … 's shape before physics" for Lyselia, and for Maegu and Woosa summoned through Dusk and Dawn. Their saved shapes and outfits applied, and a live shape pad change applied. Two Reasons logged no pose mismatches while it simulated about 170 frames a second.
- **Test build `3b6f23f1` with the original Two Reasons Body Physics 1.0.7:** Two Reasons stopped at startup, the handoff stayed off and Lyselia's shape applied directly.
- **Test build `e4496342` (the outfit change only):** Lyselia's saved shape and outfit, and Maegu's and Woosa's saved outfits, applied at once. No error was logged. Every nearby character was in the game's list, so the new path itself did not run.

Not checked in game: hired workers or another character missing from the list, a character Two Reasons doesn't simulate (the 5-second switch to Hex Appeal's own write), the refit button on an updated piece, [02] Vanilla with either Remake, and Instant Surgery 0.9.6 with the Body Physics Remake. Instant Surgery 0.9.6 has not been run in game since 1.1.9 added Remake support.

## Limits

- Install either Two Reasons Body Physics or its Remake, not both, and either Instant Surgery or its Remake. Each pair installs the same file.
- A character the Body Physics Remake doesn't simulate keeps Hex Appeal's shape but gets no body physics.
- "Compatible" means the interface Hex Appeal uses passed its live checks on that install. It does not cover a newer version's own features or settings.
- The other limits are in the [1.1.9 record](VERIFICATION-1.1.9.md).
