# Verification: 1.1.7

**Released 29 November 2026.** 1.1.7 adds Hexe Marie as a built-in character with Shape and Wardrobe, including when Dusk and Dawn summons her as a companion. She takes the Venus body in VENUS mode and keeps her own body in Vanilla. Everything else is unchanged from 1.1.6: game support for Steam and the Epic Games Store, the rendering, frame generation and NVIDIA presentation code, body resources, outfit refits, the character packs and the Wardrobe SDK.

| File | SHA-256 |
| --- | --- |
| `HexAppeal.asi` | `f9ef27c8fd3b8bf06426c20716f3129b4482f42c9e763dd792f1c048a20026ac` |
| `HexAppeal-1.1.7.zip` | `07d796183da693917309e30d775a50ee1c869eeb38317477426efc818dc16a8b` |

The character packs and `HexAppeal-Wardrobe-SDK-1.1.3.zip` are the 1.1.3 files. Their checksums are in the [1.1.3 record](VERIFICATION-1.1.3.md). The SDK's character add-on guide still describes 1.1.3's 250 pack slots; from 1.1.7 packs can use 249.

## Checked references

- **Game:** Crimson Desert 2.06.00, Steam build 26949954, and the Epic Games Store executable as in [1.1.6](VERIFICATION-1.1.6.md).
- **Dusk and Dawn 2.0.0** (Restiuscaesar) for the companion checks.
- **Mod manager and dependencies:** unchanged from [1.1.5](VERIFICATION-1.1.5.md).

## What changed

- **Hexe Marie is built in.** Hex Appeal loads her before any character pack as one fixed entry, listed under White Crow. She can't be turned off and isn't listed under Character patches. Her record is `Boss_Hexe_Marie_51312` (1000809). Her appearance is `character/appearance/2_mon/cd_m0001_00_twofeet/cd_m0001_00_hexe_marie/cd_m0001_00_hexe_marie_00001.app_xml`, which Dusk and Dawn's Hexe Marie companions also use. Her default outfit is her robe, `cd_m0001_00_hexe_marie_ub_0001_u`.
- **Her body.** Her own body is set up on the female player skeleton (`phw_01`, 462 bones) at a base scale of 1.3. In VENUS mode Hex Appeal gives her the Venus body with `CharacterScale="1.3"`, so she keeps her size. In Vanilla mode her appearance is unchanged.
- **Her page** uses the witches' Shape layout and "Shape / … AUTO" status line.
- **Pack capacity.** Hexe Marie takes the first add-on slot, so packs can use 249 of the 250 slots. A pack that defines her again is skipped. Saved add-on settings are keyed by ID and are unaffected.

## Offline checks

All **33 offline runtime checks** passed on the exact binary, including Windows FileVersion and ProductVersion 1.1.7, and **58 helper tests** passed. New and updated checks cover the following:

- **Character add-ons:** Hexe Marie loads first and resolves by record and appearance. She can't be disabled, and a pack that redefines her is skipped while she stays. The full-capacity roster and the slot positions of pack characters reflect the built-in slot.
- **Witch skin routes:** against the installed game archive, VENUS mode gives Hexe Marie the Venus body with `CharacterScale="1.3"` and no other change to her appearance. Vanilla mode leaves her appearance alone.

The player ZIP holds 140 files with both body choices. Its game files are identical to 1.1.6.

## Live checks

These ran on Steam 2.06.00 with the full PD loadout plus Dusk and Dawn 2.0.0 (AMD RX 7900 XTX):

- **Test builds `127c4781` to `f943f095`.** `f943f095` has the same code as the 1.1.7 binary; only 12 bytes differ: the version string, the version resource and the file checksums. Results:
  - Hexe Marie was listed under White Crow and recognised when summoned (Numpad 3).
  - Shape was active on her 462-bone rig, and Height, Weight, Hide outfit, saving an [HA] Wardrobe outfit and switching between Follow game and Wardrobe worked. [HA] Wardrobe appeared on her Interact prompt.
  - In VENUS mode the log read "VENUS body loaded for Hexe Marie", her baseline showed VENUS and base underwear could be toggled. The player confirmed her size, robe fit and neck seam look right.
  - Her Shape page matched White Crow's layout.
  - The player's 239 add-on characters loaded with none skipped.
- **Dusk and Dawn companions on 1.1.6:**
  - White Crow had Shape active and Wardrobe working, and the editor opened and cancelled.
  - Woosa, summoned alone and after Maegu and White Crow, had Shape active and "Outfit ready", and the editor previewed and cancelled.
  - Maegu was recognised and had her saved outfit applied.

## Limits

- Vanilla mode for Hexe Marie was checked offline only: her appearance is left unchanged, so she keeps her own body.
- Naira, Two Reasons Body Physics and the [02] Vanilla option for the witches keep the limits listed in the [1.1.5 record](VERIFICATION-1.1.5.md).
