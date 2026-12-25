# Installation

## Requirements

Use [Definitive Mod Manager (DMM)](https://www.nexusmods.com/crimsondesert/mods/633) by [AerowynX](https://www.nexusmods.com/profile/AerowynX) to import and mount the ZIP. DMM includes an ASI loader. Enable it from ASI Mods if prompted. Basic Wardrobe runs from the game once the ASI and game assets are loaded. Dynamic VENUS skin matching and automatic VENUS body routing for character add-ons use DMM's active mounted files.

Download these separately:

| Dependency | Needed for | Checked reference |
| --- | --- | --- |
| [Venus Body for Damiane](https://www.nexusmods.com/crimsondesert/mods/3318) | Only [01] VENUS; choose one Human Body or Elf Body variant | 2.6, 2.7 |
| [Instant Surgery](https://www.nexusmods.com/crimsondesert/mods/3660) **or** [Instant Surgery Remake](https://www.nexusmods.com/crimsondesert/mods/4678) | Native shaping; install one, not both | 0.9.6; Remake 1.0.1 to 1.0.4. On the 10 December 2026 update and later, use Remake 1.0.3 or newer |
| [Hex's Hentai Preset](https://www.nexusmods.com/crimsondesert/mods/4234) | HEX shapes; retain its original preset file | 1.3 preferred; 1.2 also checked |

[Two Reasons Body Physics](https://www.nexusmods.com/crimsondesert/mods/3636) is optional. Hex Appeal hands each shape to it before physics once the plugin is simulating. On Crimson Desert 2.06 that needs [Two Reasons - Ultimate Full-body Physics Remake](https://www.nexusmods.com/crimsondesert/mods/4679) by [Kendoins](https://www.nexusmods.com/crimsondesert/users/134425253), checked at 1.0.1, 1.0.2 (any of its three presets) and 1.0.3; the original 1.0.7 doesn't run on 2.06. It installs as the same `BodyPhysics.asi`, so install one or the other. Shaping works without it. The game and manager used for development are Crimson Desert 2.07.03 / Steam build 27471360 and DMM 5.6.5 (2.07.01 / Steam build 27311695 and DMM 5.6.3, the 10 December 2026 update / Steam build 27279318 and DMM 5.6.0, 2.06.01 / Steam build 27031466 and DMM 5.5.0, 2.06.00 / Steam build 26949954 and DMM 5.3.2, and 2.05.01 / Steam build 26776744 and DMM 5.0.1, were checked earlier).

**Weight needs no outfit mod.** Dancer outfit integration, colours, source detection and setup are excluded from this release pending permission. Any future integration will be a separate patch. Wardrobe's generic SDK remains available for other outfits.

## Download and install

| File | Use |
| --- | --- |
| **HexAppeal-1.2.3.zip** | Player package: runtime, body routing and default outfit refits |
| **HexAppeal-Wardrobe-SDK-1.2.2.zip** | Optional asset-free SDK for outfit creators; unchanged in 1.2.3 |
| **HexAppeal-Source-1.2.3.zip** | Optional source for the runtime and packs |
| **HexAppeal-1.2.3-Release-Bundle.zip** | Installer, source, SDK and the six optional character packs in `packs/` |

Get the files from the [GitHub 1.2.3 release](https://github.com/TAS-69/HexAppeal/releases/tag/v1.2.3). Extract the bundle if you use it, then import the inner player ZIP and any individual [character packs](Character-add-ons.md) you want.

1. Close Crimson Desert. Install DMM and either Instant Surgery or Instant Surgery Remake. Add Hex's Hentai Preset for HEX. Venus Body for Damiane is required only for the VENUS body option.
2. Import **HexAppeal-1.2.3.zip** into DMM. If upgrading, follow the cleanup below first. Keep only the current HexAppeal.asi in DMM's library.
3. Expand Hex Appeal and choose **[01] VENUS** or **[02] Vanilla**. In DMM, choosing one automatically clears the other within the same package. Enable Hex Appeal under **ASI Mods**, then mount once.
4. Launch, load near a witch and press **F9**. Open **Settings → Dependencies & paths** if detection needs a manual location.

For VENUS, let the selected Venus Body for Damiane variant (Human or Elf Body) win its body route. Witch boots use private paths, so Damiane Armor Refit Pack can retain its own boots. Vanilla also isolates the original witch bodies and underwear. You can keep Venus Body for Damiane installed for Damiane while choosing Vanilla for witches. See [Body options](Body-options.md).

Versions Hex Appeal doesn't know are checked in your game and show **Verified** once that passes. One that fails its check warns and stays usable. Missing resources, wrong paths and incompatible native interfaces block only the affected features. See [Compatibility](Compatibility.md).

**Plugins in their own folder:** DMM installs plugins into `bin64`. If you keep yours in a folder your ASI loader also reads, such as `bin64/plugins`, Hex Appeal 1.2.2 and later still find the game, DMM's files, Instant Surgery and Two Reasons. Move `HexAppeal.ini` along with `HexAppeal.asi`; if it isn't beside the plugin, the one in `bin64` is used. This setup hasn't been checked in game.

## Update or remove

**Upgrading to 1.2.3:** close the game and back up `%LOCALAPPDATA%/HexAppeal/`. Delete the previous Hex Appeal package in DMM, not just disable it, then import 1.2.3. While an older Hex Appeal package stays in DMM's library, DMM can install its plugin instead of the new one. Keep your saved settings. Remove any separate top-level VENUS/Vanilla entries left by an older import, and disable old separate Bodies/Outfit Refits and external outfit resource entries. Leave separately installed third-party mods alone.

Select exactly one new body choice, enable its ASI and mount. Check that the mod group, selected body option and sole HexAppeal ASI show 1.2.3. DMM can add a new folder beside an older installation; do not rely on importing to remove the old version for you.

The earlier packaging could split the body folders and shared files during import. The corrected ZIP uses one folder with its manifest beside it, which DMM imports as a single group. Removing the old installation avoids duplicate plugins and stale selections. Your saved profiles are stored separately and do not need resetting.

Older outfit selections are retained as unavailable, with **Default** still selectable. They are not silently replaced in the saved preferences. To remove Hex Appeal, disable both its Mods and ASI switches and remount.
