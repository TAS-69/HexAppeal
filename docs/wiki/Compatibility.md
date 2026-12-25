# Compatibility and known issues

## Checked references

Last reviewed **25 December 2026**. These versions were used for local checks.

| Component | Checked version | Scope |
| --- | --- | --- |
| Crimson Desert | **2.07.03 / Steam 27471360** (exe build 6b2386b5); **2.07.01 / Steam 27311695** (exe build 6b1b65c1); **10 December 2026 update / Steam 27279318** (exe build 6b196c20); **2.06.01 / Steam 27031466**; **2.06.00 / Steam 26949954**; **2.06.00 / Epic Games Store** confirmed by a player; **2.05.01 / Steam 26776744** retained | Native layouts, actor ownership, shaping and sampled outfit operations |
| Definitive Mod Manager | **5.6.5**, **5.6.3** and **5.6.0** with DMM Runtime **1.4.2**; **5.5.0** with Runtime **1.4.1**; **5.3.2** with Runtime **1.4.0** and **5.0.1** retained | Two body choices, ordered labels, merged appearance/registry routes and private resource mounting |
| Venus Body for Damiane | **2.6** and **2.7 Human / Elf Body** | Body format and matching skinning; Elf core session and earlier Human comparison. 2.7 differs from 2.6 only in normals and tangents; Elf 2.7 ran in game, Human 2.7 was compared offline. |
| Instant Surgery | **0.9.6** | Checked native shaping interface and live coordinated deformation |
| Instant Surgery Remake | **1.0.4**, **1.0.3**, **1.0.2**, **1.0.1** | Used in place of Instant Surgery. Shape, Height, Weight and HEX checked in game with [01] VENUS, with and without Two Reasons Body Physics. 1.0.2 was checked with Body Physics Remake 1.0.2, and 1.0.3 with Body Physics Remake 1.0.3 on the 10 December 2026 update. 1.0.4 ran on 2.07.03 with every feature Ready, without Body Physics. |
| Hex's Hentai Preset | **1.3**, with **1.2** retained | External preset parsing and regional shaping; 1.3 is preferred |
| Two Reasons Body Physics | **1.0.7** | Optional pose interface and coordinated update acknowledgement, before 2.06. 1.0.7 doesn't run on 2.06; Hex Appeal then writes shapes itself. |
| Two Reasons Body Physics Remake | **1.0.3**, **1.0.2**, **1.0.1** | Used in place of Two Reasons Body Physics on 2.06. Shapes are handed to it before physics; checked in game with [01] VENUS and Instant Surgery Remake on Lyselia, Maegu and Woosa. 1.0.2 was checked with each of its Sexualized, Realistic and Exaggerated presets, which share one `BodyPhysics.asi`. |
| Character Creator | **9.1.51**, **9.1.42**, **9.1.41** | Optional hook coexistence, startup, shaping, Wardrobe and base visibility |
| Spouse Overhaul | **0.5.0**, **0.6.0**, **0.6.1**, **0.7.1** | Optional hook coexistence. Live checks on 0.6.0 covered saved Barber changes, save reloads and Combat Gear with Lyselia. With 0.6.1 its Barber catalogue loaded in play. With 0.7.1 loaded, every feature was Ready and Wardrobe saved outfits. |
| Dusk and Dawn | **2.0.04**, **2.0.0** | Optional companions. Summoned White Crow, Maegu, Woosa and Hexe Marie keep their Shape and Wardrobe. |
| Heroine of Pywel | **2.7.3** | Optional hook coexistence. With it and Live Transmog loaded, outfits could be changed and saved. |
| DamiElf | **2.5** | Outfit source for the Venus refit. Its Bladedancer and Voiddancer sets sit past Windows' 260-character path limit and are found from 1.2.0. |

These are checked versions, not a promise that every past or future release works. From 1.2.3, a version that isn't listed shows **Verified** once it passes Hex Appeal's own checks in your game (1.2.0 to 1.2.2 called that **Compatible**): Instant Surgery's shaping functions are found and pass their self-check, Body Physics takes a shape through the handoff, a preset is read, or a character who wears the body takes a shape. For Crimson Desert itself, every address Hex Appeal needs must be found and checked, and for Character Creator and Spouse Overhaul, the outfit and underwear checks must pass with them loaded. Until then the version shows **Checking**, without a warning. If a check fails, you get a soft warning and can keep using it. **Verified** this way covers what Hex Appeal itself needs, not how every outfit or skin looks. Native layouts, function signatures, ownership and transaction checks must still pass. Another store's executable of a checked game version, such as the Epic Games Store build of 2.06.00, is recognised by its code and shows **Verified**. If an address is missing, the panel names it and the feature that goes without. 1.2.2 and 1.2.3 haven't been checked on the Epic Games Store. The static default-outfit refits were built against Venus Body for Damiane 2.6 and need a new fit review if its geometry changes. 2.7 keeps the 2.6 geometry.

**Settings → Dependencies & paths** has separate **Feature checks**, specific errors for actual interface failures, named-export validation independent of an export's address, and tolerant preset formatting. See [dependency compatibility](../DEPENDENCY-COMPATIBILITY.md) for recovery and the remaining private-interface limits.

The runtime warns about an unlisted Spouse Overhaul or Character Creator build only if its outfit or underwear checks fail. Version warnings leave Wardrobe available. Each operation still checks that the native interface and outfit are safe to use.

Both Human Body and Elf Body are recognized. Their body/hand skinning and physics match, so the existing default refits use the same baseline. Live Human checks on Elowen covered all nine combinations on Dancer, Default ↔ Dancer switching and independent minimum Height / maximum Weight on the default robe. See [Venus Body for Damiane compatibility](../VENUS-COMPATIBILITY.md) for the tested build and limits. A DMM priority rule tied to the Elf variant may need to be chosen again after switching to Human.

## Conflicts

| Overlap | Action |
| --- | --- |
| Another complete body replacement, including NaiK's Original Damiane Body | Let the selected Venus Body for Damiane variant (Human or Elf Body) win the body route |
| Damiane Armor Refit Pack on shared boot routes 0160 / 0161 / 0163 | Witch-only private boots avoid this overlap. The armour pack retains its Damiane routes. |
| Venus Body for Damiane installed for Damiane with Vanilla witches | Supported. Choose Vanilla in Hex Appeal; keep the separate Venus Body for Damiane and armour entries enabled. |
| Older Hex Appeal package still enabled | Disable the older package to avoid conflicts between its body routes and the current selection. |
| Spouse Overhaul / barber custom outfits | Use **Follow game** to leave appearance changes to Spouse Overhaul. Switch to **[SO] Barbers** once its current look is available. |
| Another modifier writing the same pose buffers | A checked transaction may reject the shape rather than overwrite foreign work |
| Another F9 binding | Change Hex Appeal's key in Settings |

## Known limits

- Install either Instant Surgery or Instant Surgery Remake, not both. Both install `InstantSurgery.asi`.
- Install either Two Reasons Body Physics or its Remake, not both. Both install `BodyPhysics.asi`.
- With the original Two Reasons Body Physics 1.0.7 loaded on 2.06.01, Instant Surgery Remake 1.0.1's own editor stayed on "Waiting for the active character". Hex Appeal's shaping worked. With the Body Physics Remake, or without Body Physics, both editors worked together.
- A character the Body Physics Remake doesn't simulate keeps Hex Appeal's shape but gets no body physics. Hex Appeal switches to its own shape write for that character after 5 seconds.
- Hair can flicker briefly when opening Spouse Overhaul's Combat Gear preview or enabling **Always Wear Gear**. Equipped combat gear remains usable.
- A brief flicker can still appear during a switch to **[SO] Barbers**.
- Changing Maegu’s Height in photo mode can shift her hood over her eyes. The fit recovered when movement resumed in the tested scene.
- Maegu and Woosa follow the selected body mode when their original PHW body and the expected mount are available. Choose outfit versions fitted for the body in use. The Black Widow VENUS pieces were checked on both characters with Venus Body for Damiane geometry.
- Extreme proportions may clip. Coordinated pose shaping is not arbitrary mesh regeneration, cloth/collider authoring or a universal outfit-fit guarantee.
- Default garment refits are fitted to Venus Body for Damiane 2.6, whose geometry 2.7 keeps; changed geometry needs a fit review.
- Controller input, every detail level, long sessions and every witch in motion have not received exhaustive live acceptance.
- Base underwear can briefly reappear while an outfit rebuild settles, before its separate visibility policy reapplies.
- The combined base bra/panties part is not exposed as independent controls. Providers may supply separate garment parts.
- The 500 ms refresh setting passed game-robe assembly tests; individual outfit textures may need a longer interval.
- Earlier private outfit material/visibility problems did not establish a universal cause. That outfit integration is not part of this release.
- Dancer dependencies, setup and colour controls are excluded pending permission. Generic SDK providers remain supported and need rendered checks with their own assets.

## What was checked

1.2.3 passed its 25 offline runtime checks and the signature test against Crimson Desert 2.07.03. It was checked in game on Steam 2.07.03 in VENUS with Instant Surgery Remake 1.0.4, DMM 5.6.5, Character Creator 9.1.51, Spouse Overhaul 0.7.1, Dusk and Dawn 2.0.04 and Heroine of Pywel 2.7.3, on Elowen and add-on characters. The body files came from a test body mod, not from Venus Body for Damiane as released. The [1.2.3 record](../VERIFICATION-1.2.3.md) lists what each build covered. Not checked with 1.2.3: importing the ZIP through DMM, the Epic Games Store, [02] Vanilla, Instant Surgery 0.9.6, Two Reasons Body Physics, plugins kept outside `bin64` and outfits from Wardrobe SDK mods. 1.2.2 passed its 25 offline runtime checks and the signature test against 2.07.01 and the 10 December 2026 update, and was checked in game on Steam 2.07.01 in VENUS with Instant Surgery Remake 1.0.3, Two Reasons Body Physics Remake 1.0.3, DMM 5.6.3 and Dusk and Dawn 2.0.04, on Lyselia, Bari, White Crow, Hexe Marie and the Alida pack. The [1.2.2 record](../VERIFICATION-1.2.2.md) lists what each build covered. Not checked with 1.2.2: the Epic Games Store, [02] Vanilla, Instant Surgery 0.9.6, plugins kept outside `bin64` and outfits from Wardrobe SDK mods. 1.2.1 passed its 25 offline runtime checks and the signature test against the updated game, and was checked in game on Crimson Desert's 10 December 2026 update in VENUS with Instant Surgery Remake 1.0.3, Two Reasons Body Physics Remake 1.0.3 and DMM 5.6.0: the release binary learned what the update hid, found every address and showed the game as verified, and test builds covered Shape, Weight, saved outfits, Hide outfit, base underwear, the [HA] Wardrobe row and the Interact preview on Elowen and Lyselia. Not checked with 1.2.1: [02] Vanilla, Instant Surgery 0.9.6, the character packs, Hexe Marie and add-on characters. The 1.2.0 release passed 37 offline runtime checks and 58 helper tests. 1.2.0 was checked in game on Crimson Desert 2.06.01 in VENUS with Instant Surgery Remake 1.0.2 and Two Reasons Body Physics Remake 1.0.2: the release binary handed its shapes to Body Physics with every dependency verified, and test builds covered each Body Physics preset, the Compatible state for unlisted plugin versions and the DamiElf 2.5 outfit in the Venus refit. Instant Surgery 0.9.6 has not been rerun in game since 1.1.9 added Remake support. Live DMM imports of the 1.1.3 release covered VENUS and Vanilla, the six character packs, Woosa & Maegu’s saved disabled state through its 1.0.1 update and a full 250-record roster. They cover dependency variants, Wardrobe slots and the stock equipment catalogue, wearer names on default outfit pieces, Barber looks, outfit providers, skin routes, character add-ons and game signature lookup. The native fixture covers all nine blends, 44 weighted cases and eleven reference poses. Earlier live tests near Elowen checked both body choices with the armour pack enabled.

The optional SDK base-underwear replacement policy is covered by native ownership/visibility fixtures. A separately authored custom outfit still needs its own rendered acceptance. Earlier refresh, Human-body, all-witch and moving-cloth evidence retains its original scope. See the [1.2.0](../VERIFICATION-1.2.0.md), [1.1.9](../VERIFICATION-1.1.9.md), [1.1.8](../VERIFICATION-1.1.8.md), [1.1.7](../VERIFICATION-1.1.7.md), [1.1.6](../VERIFICATION-1.1.6.md), [1.1.5](../VERIFICATION-1.1.5.md) and [1.1.3](../VERIFICATION-1.1.3.md) verification records for the exact builds and test scope, and the [1.0.2 record](../VERIFICATION-1.0.2.md) for the earlier body and packaging checks.

## Troubleshooting

**F9 does nothing:** confirm the ASI loader and only one HexAppeal.asi, then check the log and key binding. A plugin update requires a full game restart.

**Game closes during startup:** the Steam overlay can crash in its own swapchain code when several mods start at the same moment, most often on the first launch after a restart. Turn off "Enable the Steam Overlay while in-game" for Crimson Desert in Steam. Since 1.1.2, Hex Appeal no longer creates a test swapchain during startup.

**Graphics compatibility.** A player on an NVIDIA RTX 5070 who saw the UI shimmer confirmed that Hex Appeal 1.1.2 resolved it with DLSS Frame Generation enabled, and later confirmed a 1.1.3 test build. Another NVIDIA player, whose game presents through NvPresent64.dll, confirmed that F9 and the Wardrobe appear with the 1.1.4 fix. On setups where 1.1.3 already drew, 1.1.4 draws the same way.

**To report a problem**, send the file from **F9 → Log → Save report**. Look for `HexAppeal-report-*.txt` in `%LOCALAPPDATA%\HexAppeal`. It includes the exact build, feature and dependency checks, and graphics details such as your GPU and Frame Generation setting. If the game closes before you can open F9, or F9 won’t open, send `%LOCALAPPDATA%\HexAppeal\HexAppeal.log`. Its first line identifies the build.

**Preset not detected:** automatic discovery checks DMM's configured storage, mounted source paths, portable locations and Instant Surgery preset folders. Nested and renamed supported presets are accepted. In Settings, select an extracted `.ini` or its folder; clear the override to resume automatic detection. An invalid manual path is reported directly.

**Saved / waiting:** bring the selected witch into view and inspect Dependencies & paths. Downloaded files and active mounted files are different checks.

**"Hex Appeal is learning this version of Crimson Desert":** recent versions of the game hide some things from mods, so Hex Appeal learns them each time you start, from the characters around you. It's usually done while the world loads. It needs to see at least one other person, so it can take longer somewhere empty. If it stays with people around, the panel says what is still missing: please send a report.

**[HA] Wardrobe isn't in the Interact menu:** look at the Wardrobe tab. If it says the option isn't in the game's data, DMM hasn't added it: update DMM to its latest version, keep one Hex Appeal body option on, mount again and restart. **Edit [HA] Wardrobe** in F9 works either way.

**A witch has the vanilla body in VENUS:** for Hexe Marie and add-on characters on DMM 5.6 or newer, update to 1.2.3. It also waits for DMM when that starts slowly. For the others, read DMM's message after mounting: if another mod changes the same character's look, DMM leaves one of the two out and names both. Untick or move the other mod, then mount again.

**Outfit is active but not visible:** check **Hide outfit** and the slots under **Outfit slots**. From 1.2.2 the status says when Hide outfit is hiding it, and the log lists which worn parts are shown, hidden or missing a model.

**Outfit stays default:** confirm its resources are mounted and the actor is wearing a recognized default, rather than custom spouse/barber equipment. Let the world and assembly finish loading.

**Outfit waiting:** check the message below the profile selector. You can choose a profile while the game loads the character or recovers its outfit functions. An unverified mod version is informational. Hex Appeal checks the game hook and the character's live outfit before applying the change.

**The game's outfit function is covered by, or "routes into", another mod:** other mods can hook the same function Wardrobe uses. Up to 1.2.2, a hook that changed more than its first 15 bytes kept Wardrobe off. From 1.2.3 Hex Appeal joins the game's code after the hook. If the message still appears, it lists what is on the function. Please send **F9 → Log → Save report**.

Hover a blocked control or its status to see the reason. For mounted files, Hex Appeal shows the active source and game file when DMM identifies them. For a native hook, it shows the failed check and the plugin the entry routes into when that destination can be identified. **Log → Save report** includes the same dependency details.

Wardrobe displays the exact startup blocker in the panel. Its outfit controls use their own checks. Optional appearance tracing can be skipped when another mod owns that hook. If an outfit change is unconfirmed, that instance waits for the new outfit to appear while other witches remain available. **Custom outfit retained** means the witch is wearing equipment assigned by another mod. Base underwear can still operate on the game's separate underwear part. Underwear built into a custom mesh follows that outfit's own visibility support.

**Underwear removers** follow their own visibility rules in **Base underwear**. If the remover only hides a mesh, Hex Appeal can show it again when you take back control. If the remover drops the mesh reference, Wardrobe disables **Hide base bra & panties** for that witch and explains why.

Shape checks the mounted body independently. If a remover redirects a witch to a compatible replacement, the midpoint follows that body and the Log lists the affected witch. The other witches keep their selected bodies. If a replacement is missing or uses an unsupported rig, only its assigned witch is skipped.

**Provider colour or materials look wrong:** check resource conflicts, test a fresh save load and full restart, and report whether it happens with original resources and neutral shaping. Include the selected colour/shape, witch, game/dependency versions and a screenshot. Do not assume every material issue comes from shaping.

**Crash:** close the game and disable Hex Appeal through DMM for a comparison. Keep a copy of the relevant logs before retrying. A log being active at the crash is timing evidence, not proof of its cause.
