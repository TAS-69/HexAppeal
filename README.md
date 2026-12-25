<p align="center"><img src="docs/assets/banner.png" alt="Hex Appeal — Even dark magic deserves better curves" width="100%"></p>
<p align="center"><b>VENUS. HEX. FLAT. Your questionable little blend of all three.</b></p>
<p align="center"><img src="https://img.shields.io/badge/VERSION-1.2.3-631d48?style=for-the-badge&amp;labelColor=201525" alt="Version 1.2.3"> <img src="https://img.shields.io/badge/ORIGINAL_CODE-0BSD-dcb782?style=for-the-badge&amp;labelColor=201525" alt="Original code: 0BSD"> <img src="https://img.shields.io/badge/OPEN_PANEL-F9-c35a94?style=for-the-badge&amp;labelColor=201525" alt="Open panel: F9"></p>

Applies Venus Body for Damiane to every witch in Crimson Desert. Because even dark magic deserves better curves.

Choose **VENUS** for the witches or keep their original **Vanilla** bodies. Press **F9** to mix shapes, adjust Height and Weight, and save a look in Wardrobe.

**Version 1.2.3** keeps Wardrobe working next to more mods that hook the game's outfit function, and gives add-on characters their VENUS body even when DMM starts slowly. A mod version it doesn't know shows as Verified once Hex Appeal's own checks pass in your game. It was checked on Crimson Desert 2.07.03. It keeps 1.2.2, which works with Crimson Desert 2.07.01, brings the VENUS body back to Hexe Marie and add-on characters on DMM 5.6, and learns a new game version more reliably. It also fixes why 1.2.1 found nothing on the Epic Games Store, though that copy of the game isn't available here, so it hasn't been checked there. It keeps 1.2.1's support for the 10 December 2026 update and for Instant Surgery Remake and Two Reasons Body Physics Remake 1.0.3. It also keeps 1.2.0, which works with Two Reasons Body Physics Remake 1.0.1 and 1.0.2, handing each shape to it before physics, verifies Instant Surgery Remake 1.0.2, accepts newer plugin versions once they pass its live checks, finds deeply nested outfit mods such as DamiElf 2.5 for the Venus refit, and applies saved outfits to characters missing from the game's loaded-character list. It keeps 1.1.9's support for Crimson Desert 2.06.01 and Instant Surgery Remake, 1.1.8's experimental Venus refit, 1.1.7's built-in Hexe Marie, 1.1.6's support for Crimson Desert 2.06.00 on Steam and the Epic Games Store and 1.1.4's fix for F9 on some NVIDIA setups. It builds on 1.1.3, which checks for supported game functions after a Crimson Desert update, restores the wearer names on default witch outfit pieces and supports character packs, now up to 249 records. The startup log records the exact build, and **F9 → Log → Save report** collects graphics details on demand. Delete the previous Hex Appeal package in DMM before installing. See the [changelog](CHANGELOG.md) for details.

**[Downloads](https://github.com/TAS-69/HexAppeal/releases) · [Install](docs/wiki/Installation.md) · [Player guide](docs/wiki/Home.md) · [Wardrobe SDK](docs/wiki/SDK-quick-start.md) · [Requirements & credits](DEPENDENCIES-AND-REFERENCES.md)**

## A little witchcraft

| Shape | Wardrobe | Make it yours |
| :--- | :--- | :--- |
| Independent HEX / baseline / FLAT top and bottom, blended on one pad | Default outfit or a separately installed SDK provider | Six saved witch profiles and All witches |
| All nine combinations, with gentle sticky points | Provider-defined variants, toggles and refresh | Independent Height and Weight |
| Compatible body and outfit pose deformation | Independent Hide outfit and Base underwear sections | F9, rescaling, input blocking and a pinnable quick panel |
| Included default-outfit refits | Open SDK for variants, toggles and opt-in clothing/underwear visibility | Automatic saves and restoration after loading |

Supported human forms: **Lyselia, Bari, Areciel, Elowen, Sylvia, White Crow and Hexe Marie**, including the alternate Bari appearance. Bird/drone White Crow is outside this scope.

<p align="center"><img src="docs/assets/shape-pad.svg" alt="Nine top and bottom combinations on the shape pad, with separate height and weight controls" width="820"></p>

## Get started

1. Install **DMM** and either **Instant Surgery** or **Instant Surgery Remake** (not both; on the 10 December 2026 update and later, Remake 1.0.3 or newer). Add **Hex's Hentai Preset** for HEX; add one **Venus Body for Damiane** variant (Human Body or Elf Body) if choosing VENUS. DMM includes ASI loader installation.
2. Close the game and import **HexAppeal-1.2.3.zip** into **Definitive Mod Manager**. Enable exactly **[01] VENUS** or **[02] Vanilla**, plus its ASI switch, then mount once. When upgrading, delete the previous Hex Appeal package in DMM first, not just disable it: DMM can otherwise install the older plugin. Keep your saved settings. See [upgrading](docs/wiki/Installation.md#update-or-remove).
3. Load a save near a witch and press **F9**. Check **Settings → Dependencies & paths** if something is unavailable.

The [installation guide](docs/wiki/Installation.md) covers packages and priorities. Players need no Python or outfit setup; Python is needed for building tools.

## Character packs

The 1.2.3 release bundle includes the optional packs for **Alida, Naira, Nevra Yailar, Rucchia, Selvia, and Woosa & Maegu**, unchanged from 1.1.3. Woosa & Maegu 1.0.1 has one F9 sidebar entry with a dropdown. Each character keeps her own saved look. Naira and Rucchia can share settings between their game records or edit them separately. See [Character add-ons](docs/wiki/Character-add-ons.md) for pack versions and installation.

## In game

<img src="docs/assets/bodyshaping.png" alt="Actual gameplay screenshot: the Hex Appeal shape panel beside Elowen in her cabin" width="100%">

*Actual gameplay screenshot supplied with the project. The banner is promotional artwork.*

## Outfit creators welcome

Register an outfit's real name and the options it actually supports. Wardrobe handles the menu, saved choices, witch targeting and pins; your mod supplies its own assets. Use engine visibility parts, complete prefab variants or your own renderer. Start with the [beginner SDK guide](docs/wiki/SDK-quick-start.md), then use the [advanced examples](docs/wiki/SDK-examples.md) for complete colour/toggle matrices, provider lifecycle, effective visibility, rebuilt instances and refresh/error handling.

## A few things to know

Base underwear does not remove arbitrary geometry from other outfits. Each provider declares what its resources support. Extreme proportions can still clip. See [compatibility and tested limits](docs/wiki/Compatibility.md).

- **Game closes during startup:** the Steam overlay can crash in its own swapchain code when several mods start at the same moment, most often on the first launch after a restart. Turn off "Enable the Steam Overlay while in-game" for Crimson Desert in Steam.
- **Graphics compatibility.** A player on an NVIDIA RTX 5070 who saw the UI shimmer confirmed that Hex Appeal 1.1.2 resolved it with DLSS Frame Generation enabled, and later confirmed a 1.1.3 test build. Another NVIDIA player, whose game presents through NvPresent64.dll, confirmed that F9 and the Wardrobe appear with the 1.1.4 fix. On setups where 1.1.3 already drew, 1.1.4 draws the same way.
- **To report a problem**, send the file from **F9 → Log → Save report**. It includes the exact build, diagnostic checks and graphics settings. If the game closes before you can open F9, or F9 won’t open, send `%LOCALAPPDATA%\HexAppeal\HexAppeal.log`.

**Validation.** 1.2.3 passes its 25 offline runtime checks and the signature test against Crimson Desert 2.07.03. It was checked in game on Steam 2.07.03 in VENUS with Instant Surgery Remake 1.0.4, DMM 5.6.5, Character Creator 9.1.51, Spouse Overhaul 0.7.1, Dusk and Dawn 2.0.04 and Heroine of Pywel 2.7.3. The body files came from a test body mod, not from Venus Body for Damiane as released. See the [1.2.3 verification record](docs/VERIFICATION-1.2.3.md) for what was checked and what wasn't. 1.2.2 passes its 25 offline runtime checks and the signature test against Crimson Desert 2.07.01 and the 10 December 2026 update. It was checked in game on Steam 2.07.01 in VENUS with Instant Surgery Remake and Two Reasons Body Physics Remake 1.0.3, DMM 5.6.3 and Dusk and Dawn 2.0.04. See the [1.2.2 verification record](docs/VERIFICATION-1.2.2.md) for what was checked and what wasn't. 1.2.1 was checked in game on Crimson Desert's 10 December 2026 update in VENUS with Instant Surgery Remake 1.0.3, Two Reasons Body Physics Remake 1.0.3 and DMM 5.6.0: the release binary learned what the update hid, found every address and showed the game as verified, and test builds covered Shape, Weight, saved outfits, Hide outfit, base underwear, the **[HA] Wardrobe** row and the Interact preview on Elowen and Lyselia, playing as Damiane and as Kliff. See the [1.2.1 verification record](docs/VERIFICATION-1.2.1.md). 1.2.0 was checked in game on Crimson Desert 2.06.01 in VENUS with Instant Surgery Remake 1.0.2 and Two Reasons Body Physics Remake 1.0.2: the release binary handed its shapes to Body Physics with every dependency verified, and test builds covered each Body Physics preset, the Compatible state for unlisted plugin versions and the DamiElf 2.5 outfit in the Venus refit. Instant Surgery 0.9.6 has not been rerun in game since 1.1.9 added Remake support. The 1.1.3 release ZIP was imported through DMM and tested with both body options. See the [1.2.0 verification record](docs/VERIFICATION-1.2.0.md) for the test scope and checksums.

Downloaded bodies, presets, plugins and outfit files are **external dependencies**. They are not included here. My code and SDK are **0BSD**; compiled overlay/library adaptations retain their own notices. Original witch bodies, underwear and default garment resources remain Pearl Abyss content. Thanks to **Kasprutz, Hex0x0, AlexeySova, Vincent1681**, and everyone credited in [dependency use & credits](DEPENDENCIES-AND-REFERENCES.md).
