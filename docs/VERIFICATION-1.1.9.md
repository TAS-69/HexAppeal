# Verification: 1.1.9

**Released 2 December 2026.** 1.1.9 supports Crimson Desert 2.06.01 on Steam, verifies Venus Body for Damiane 2.7 and works with Instant Surgery Remake 1.0.1. The drawing, frame generation and NVIDIA presentation code and the F9 menu are byte-identical to 1.1.8. Body resources, the default outfit refits, the Venus refit, the character packs and the Wardrobe SDK are unchanged.

| File | SHA-256 |
| --- | --- |
| `HexAppeal.asi` | `57dea0385369b6d36338a142ad4210fcd2446d984ca19ffd5fc67f6912859c5a` |
| `HexAppeal-1.1.9.zip` | `933cb07f255b4c12c4063b8c81173ec1925057fb66205bc10a75762ca91cce2b` |

The character packs and `HexAppeal-Wardrobe-SDK-1.1.3.zip` are the 1.1.3 files. Their checksums are in the [1.1.3 record](VERIFICATION-1.1.3.md).

## Checked references

- **Game:** Crimson Desert 2.06.01, Steam build 27031466, `CrimsonDesert.exe` SHA-256 `08d72c2b1a7c938c50ff17b328b7f6719ccf84cefd58c67ae8d0e68676a4f954`. The 2.06.00 Steam and Epic Games Store references are as in [1.1.6](VERIFICATION-1.1.6.md).
- **Venus Body for Damiane 2.7**, Elf `df7cf6647db50223eab1e973975f4d5ac80f5255bf33c4f03d175090f9eb903a` and Human `67c380bd02c210d60f74abf2459b10c455ff3736c62161e54ad3268c8783fd9a`.
- **Mod manager:** DMM 5.5.0. Its runtime is newer than the checked one, so Hex Appeal checks the mounted file records instead.
- **Instant Surgery - Ultimate Body Editor Remake 1.0.1** by Kendoins (Nexus 4678), `InstantSurgery.asi` SHA-256 `4be9e97f9c8c01e7927893f82d0d69c1072c0b79ab77d27de2f898a0601277ae`.
- Instant Surgery 0.9.6, Character Creator 9.1.42, Spouse Overhaul 0.6.1 and Dusk and Dawn 2.0.0 as in earlier records.

## What changed

- **2.06.01.** The Interact row builder keeps its address, arguments and menu offsets but has a 16-byte smaller stack frame, so its signature and entry check no longer matched and the whole native preview stayed off. An alternate signature and entry check cover it. The other 2.06 addresses resolve with the existing signatures.
- **Venus Body for Damiane 2.7** hashes are added. Against 2.6 only normals and tangents differ; see [the comparison](VENUS-COMPATIBILITY.md).
- **Instant Surgery Remake.** The Remake is the same code compiled again, so its functions, tables and lock moved. 0.9.6 is still recognised first, by its existing checks and addresses. If it isn't 0.9.6, Hex Appeal looks for eleven signatures in the loaded `InstantSurgery.asi`; each must match exactly once and each table must sit in the expected kind of section. A neutral shape must then resolve to zero and convert to full scale before shaping starts. Anything else is refused as before.
  - The Remake searches for the game's animation upload while it starts, so Hex Appeal waits for that search before attaching to the same function. If the Remake attached first, Hex Appeal accepts that hook and chains to it. A hook from any other mod is still refused.
  - A character Hex Appeal shapes is not also shaped by the Remake, as with Instant Surgery before 2.06.
- **Diagnostics.** The report shows when outfits were last updated and when loaded characters were last scanned. Opening **[HA] Wardrobe** logs the same, and a scan that stops for 30 seconds logs the reason.
- **Added for reports that were not reproduced:**
  - An add-on character whose shape was never saved now counts toward Shape readiness. Before, only a witch or an already shaped add-on did.
  - The character the player opens **[HA] Wardrobe** on keeps getting outfit updates while she is loaded, even if the loaded-actor scan does not list her. For add-ons, that copy also takes over from another loaded copy, as it already did for witches.
  - The outfit job moves to the calling game thread when its current thread has made no frame call for three seconds and is not inside the job.

## Offline checks

All **35 offline runtime checks** passed on the exact binary, including Windows FileVersion and ProductVersion 1.1.9, and **58 helper tests** passed. The signature check pins the 2.06.01 addresses on the installed executable, and the frame dispatch test covers the handover rule. The 2.06.00 executable was not available for this release's signature check; its signatures and checked addresses are unchanged.

Two of the checks run on the Remake: its interface addresses and menu commands, and refusal when a signature is changed. Outside the suite, 0.9.6 and the Remake were run side by side in isolated images on a 462-bone rig, in two poses, over 2,378 shapes: every preset combination, single sliders, left and right offsets, macros, contours and random mixes. The results were identical to the last byte.

The player ZIP holds 140 files with both body choices. Its game files are identical to 1.1.8.

## Live checks

These ran on Steam 2.06.01 with Venus Body for Damiane 2.7 (Elf) and the PD loadout (AMD RX 7900 XTX), with Camp Happens Enhanced unticked. They used test builds from this source. The released binary differs from `56f0dd87` only by listing Remake 1.0.1 as verified, and has not itself run in game. The `44ee0470` and `da745a11` runs were made before Remake support was added. Instant Surgery 0.9.6 has not been run in game since then; its addresses, byte checks and shaping results were checked offline.

- **Test build `44ee0470`, [01] VENUS:** a saved outfit applied on load. The native **[HA] Wardrobe** opened on Lyselia with the Interact camera and character hold, previewed a change, and Cancel closed the native session and restored the outfit. Maegu (a Dusk and Dawn companion) was recognised and got the saved outfit, and the add-on editor opened and cancelled from F9. The report showed Venus Body for Damiane 2.7 as verified.
- **Test build `da745a11`, [02] Vanilla:** the same checks passed, plus **Apply and save** through the native Wardrobe and back. The report showed the game as verified and all seven witch body routes checked. The log held no errors.
- **Test build `da745a11`, [01] VENUS:** the save loaded, Shape was ready and the saved outfit applied.

- **Test build `56f0dd87`, [01] VENUS, Instant Surgery Remake 1.0.1 with Two Reasons Body Physics 1.0.7 loaded:** the Remake found its game functions, Hex Appeal attached and reported Shape ready, the saved shape and outfit applied on load, and changing the shape pad, Height and Weight changed Lyselia on screen. The Remake's menu opened, but its editor stayed on "Waiting for the active character". From its code, it leaves its game hook out while `BodyPhysics.asi` is loaded without its bridge; Hex Appeal does not touch the call it checks.
- **Test build `56f0dd87`, the same setup without Body Physics:** the Remake attached first and Hex Appeal chained after it. The Remake's editor listed Kliff and wrote its preview to him while Hex Appeal's shape pad and Height changed Lyselia. Neither log held an error.

The Remake was not checked with [02] Vanilla, on add-on characters, or with a Remake preset on a character Hex Appeal shapes. The three additions for reports that were not reproduced, and the native **[HA] Wardrobe** on an add-on character, were not checked in game.

## Limits

- With "No Underwear - NPCs" enabled, DMM applies only one of the two changes to Sylvia's body and leaves out Hex Appeal's. In VENUS nothing changes for her. In Vanilla she keeps No Underwear's copy of Damiane's body; Hex Appeal shows a warning and her controls stay usable.
- Two Reasons Body Physics keeps the limit listed in the [1.1.5 record](VERIFICATION-1.1.5.md). The refit limits are in the [1.1.8 record](VERIFICATION-1.1.8.md).
