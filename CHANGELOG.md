# Changes

## 1.2.3

- **Wardrobe works next to more mods.** Hex Appeal shares the game's outfit function with other mods. If one of them changed more of it than 1.2.2 expected, Wardrobe kept **Apply and save** off, with a message such as "currently routes into Heroine of Pywel". Hex Appeal now looks at what was changed and joins the game's code after it. Checked in game with a test plugin that makes such a change, next to Live Transmog and Heroine of Pywel 2.7.3: taking a piece off, putting it back and **Apply and save** all worked. I don't know which mod caused it for the player who reported it, so **their own setup isn't confirmed yet**.
- If another mod covers too much of that function, Wardrobe still waits, but its message now lists what is on the function. **Save report** has the same line, so please send it if you see that message.
- **Add-on characters get their VENUS body even when DMM starts slowly.** Hex Appeal waited about 1.5 seconds for DMM's files, and if they weren't ready, Hexe Marie, add-on characters and **Match Damiane's VENUS skin** went without until the next launch. It now waits up to two minutes. If that takes longer than five seconds, the log and **Save report** say what it's waiting for. Checked in game with DMM's files held back for 8 seconds: four add-on characters still loaded their VENUS body.
- **Mod versions that work now show Verified.** Instant Surgery Remake **1.0.4**, Character Creator **9.1.51** and Spouse Overhaul **0.7.1** are tested, so they show it at once, and so does Crimson Desert **2.07.03**. Any other version shows **Checking** until Hex Appeal has tried it in your game, then **Verified** once its own check passes, instead of **Compatible** or a yellow **!**. That now includes the preset and the body: a body is checked when a character who wears it takes a shape. You only get a warning if a check fails, or can't be done because Instant Surgery isn't working, and you can still use the controls then. The check covers what Hex Appeal needs, not how skin or outfits look on a body it doesn't know.
- When a witch is too far away or out of view, the Wardrobe editor says to bring the character into view and closer. Before, it could keep showing an old status.
- Hex Appeal now sets aside the memory its later hooks need as soon as it loads, so other mods can't use it up first. If its animation hook can't start, it tries again for 15 seconds before using Instant Surgery's own update instead. Running out of that memory once kept Wardrobe off here for two minutes. I haven't seen either change rescue a real failure, so these two are **not checked in game**.
- The log names a plugin version it doesn't know once, instead of every two seconds while Wardrobe is starting. The Shape tooltip no longer shows the same warning twice.
- Checked in game on Crimson Desert **2.07.03** (Steam) with **[01] VENUS**, DMM 5.6.5, Instant Surgery Remake 1.0.4, Character Creator 9.1.51, Spouse Overhaul 0.7.1 and Dusk and Dawn 2.0.04. The plugin in this release ran there itself: every version showed Verified, and an outfit change was saved and put back. The body files came from a test body mod, so Venus Body for Damiane as released wasn't checked. Neither were Two Reasons Body Physics, [02] Vanilla, the Epic Games Store and importing this ZIP through DMM.
- The body options, outfit refits, character packs and Wardrobe SDK are the same as in 1.2.2.

## 1.2.2

- Works with Crimson Desert **2.07.01** (11 December 2026), checked in game on Steam with [01] VENUS.
- **Epic Games Store:** 1.2.1 stopped at `characterInfo` there and left every feature off, because two of its code signatures contained bytes only Steam's copy of the game has. My mistake, and fixed: both are replaced, and a test now refuses any signature like that. **Not checked on the Epic Games Store**, as I don't have that copy of the game.
- **Hexe Marie and add-on characters get their VENUS body again** with **DMM 5.6** and newer, and **Match Damiane's VENUS skin** works again. DMM 5.6 changed the part Hex Appeal uses for both, so they had been off since 10 December. Hex Appeal now finds that part by its code, so a later DMM version shouldn't break it the same way.
- Hex Appeal learns a new game version more reliably. It no longer needs Kliff in the game's main player slot or eight similar characters nearby, checks what it learns on people who are really drawn, and keeps trying for as long as you play instead of giving up after 30 minutes. Until it's done, the Shape and Wardrobe tabs say so instead of asking for files you already have. If it takes unusually long, they say what is still missing.
- If the **[HA] Wardrobe** option isn't in the game's Interact data, the Wardrobe tab, the log and **Save report** now say so and how to fix it: update DMM, keep one Hex Appeal body option on, mount again and restart. I haven't seen that notice in game, as the option is in place here.
- Changing an outfit while **Hide outfit** is on no longer leaves some of the new clothes invisible once you turn it off.
- Clothes you try on in the **[HA] Wardrobe** editor show even with **Hide outfit** on, and the outfit status says when **Hide outfit** is what's hiding them.
- Small game updates no longer show "has not been verified". If Hex Appeal finds and checks every game address it needs, the game shows as **Compatible**. If something is missing, the panel names it and the feature that goes without. Newer versions of **Character Creator** and **Spouse Overhaul** lose the warning the same way, once the outfit and underwear checks pass with them loaded.
- Plugins can be kept in a folder of their own, such as `bin64/plugins`. Hex Appeal finds the game, DMM's files, Instant Surgery and Two Reasons from there, and uses the `HexAppeal.ini` in `bin64` if there is none beside it. **Not checked in game.**
- If two copies of an add-on character are loaded with **Hide outfit** on and you open the editor on the second, the first gets her clothes back.
- The Interact preview's hold is now checked on a witch who is walking about: she stops for the editor and walks on when you close it.
- Three seconds after an outfit goes on, the log lists which of its parts are shown, hidden by Hex Appeal, switched off by something else, or missing a model. If an outfit is on but you can't see it, that line in **Save report** says why.
- The Wardrobe SDK has the same API as 1.1.3, with its guides brought up to date.

## 1.2.1

- Works with Crimson Desert's **2026-12-10 update** (Steam, game build 6b196c20). That build drops the class names Hex Appeal used to find characters, so Hex Appeal now learns them from the running game once you're in the world, usually within a minute or two of loading in. The log lists each one as it's learned. Checked in game on Elowen and Lyselia, playing as Damiane and as Kliff, with Kendoins' updated **Instant Surgery Remake 1.0.3** and **Two Reasons Remake 1.0.3**, and DMM 5.6.0: Shape, Weight, the HEX preset, saved outfits, outfit switching, **Hide outfit**, base underwear and the **[HA] Wardrobe** Interact row.
- Shaping reads each body where the update moved its parts. Hex Appeal now takes those positions from the game's own animation code at startup, so a later build that moves them again is followed without an update.
- **Outfit update range** now counts from the character you're steering. Since the update the game keeps Kliff in its main player slot while you play Damiane or Oongka, so a witch standing next to Damiane counted as far away and Wardrobe left her alone.
- **[HA] Wardrobe** shows on the Interact menu again. The update's copy protection moved some of the game's menu code where Hex Appeal can't find it, so on such a build the row goes into any of the witch's interaction lists that holds the game's own Interact entry. The log names each place the row was added, once.
- The Interact preview holds the witch again. The update moved the Interact menu's own fields 8 bytes on, made its rows bigger and gave its confirm step a larger frame, so the preview route stood down. Hex Appeal now reads the menu's layout from the game's code that picks a row, and the log says what it found. Checked in game on Elowen and Lyselia: picking **[HA] Wardrobe** entered the game's Interact mode for the preview and left it cleanly. Neither witch was walking about at the time, so the hold itself was only seen to engage.
- The 10 December 2026 update on Steam, **Instant Surgery Remake 1.0.3** and **Two Reasons Body Physics Remake 1.0.3** are verified versions, so **Settings → Dependencies & paths** no longer says the game "has not been verified", and the two plugins show Verified instead of Compatible.
- Two of the alternative menu builders the game used on 2.06 aren't found on this build. Neither the **[HA] Wardrobe** row nor the preview needs them, and the log now says so as a note rather than an error.

## 1.2.0

- Works with **Two Reasons - Ultimate Full-body Physics Remake** 1.0.1 and 1.0.2 by Kendoins, which runs on Crimson Desert 2.06. Hex Appeal hands each character's shape to it before physics, so the shape and the body physics both apply. Before, Hex Appeal wrote the shape itself on 2.06 and Body Physics then skipped that character. The handoff starts only once Body Physics is simulating; with the original Two Reasons Body Physics 1.0.7, which doesn't run on 2.06, shaping works as before. A character Body Physics doesn't take within 5 seconds keeps Hex Appeal's own shape write. Checked in game with **[01] VENUS** and Instant Surgery Remake, and with each of 1.0.2's Sexualized, Realistic and Exaggerated presets.
- **Instant Surgery Remake 1.0.2** is a verified version. It returns a larger character record than 1.0.1, so Hex Appeal now gives that call more room and reads the record only on Instant Surgery 0.9.6.
- **Newer plugin versions work without a warning.** A version of Instant Surgery (original or Remake) or Two Reasons Body Physics that Hex Appeal hasn't been checked with now shows **Compatible** in **Settings → Dependencies & paths** once it passes Hex Appeal's live checks: Instant Surgery's shaping functions are found and pass their self-check, or Body Physics takes a shape through the handoff. Before, it showed **Unverified** with a warning even when everything worked. A version that fails a check still shows the warning, or blocks the feature it breaks.
- The Venus refit now finds pieces in outfit mods nested past Windows' 260-character path limit, such as the Bladedancer and Voiddancer sets in **DamiElf 2.5**. Before, those pieces showed "Not found in the game or your mods".
- The Venus refit notices when an outfit mod has changed a piece since it was refit, and when a piece now fits Venus without its older refit. **Outfit details** says which, and **Refit again with current settings** (or **Remove older refits**) replaces or removes those refits. Only refits made with 1.2.0 or later remember their original piece, so refits made by 1.1.8 or 1.1.9 can't show "made from an earlier version".
- **DMM 5.5.0**'s updated runtime (DmmRuntime 1.4.1) is a checked version. Skin tone already worked with it through Hex Appeal's live check, which only added a log note.
- Saved outfits now apply to characters the game draws but leaves out of its list of loaded characters, such as some hired workers. Before, they kept their default clothes until you opened **[HA] Wardrobe** on them. Within your outfit update range, Hex Appeal now also uses the characters the game is animating. **Not checked in game** with hired workers; witches and add-on characters still got their saved outfits at once.

## 1.1.9

- Supports and verifies Crimson Desert **2.06.01** on Steam. 1.1.8 couldn't find one changed Interact menu function on it, so the native **[HA] Wardrobe** preview stayed off and the game showed as not verified. The Interact camera, depth of field and character hold work again, with **[01] VENUS** and **[02] Vanilla**.
- **Venus Body for Damiane 2.7** (Human and Elf) is now a verified version. Compared with 2.6 only its normals and tangents changed, so the default outfits and your own refits keep their fit.
- Works with **Instant Surgery - Ultimate Body Editor Remake 1.0.1** by Kendoins, as an alternative to Instant Surgery 0.9.6. Use one or the other: both install `InstantSurgery.asi`. Hex Appeal finds the Remake's functions by code signature and keeps its 0.9.6 checks unchanged. Checked in game with **[01] VENUS**. Other builds of the same code run with the usual "not verified" warning if every signature matches.
- **F9 → Log** now shows when outfits were last updated and when loaded characters were last scanned.
- Added for reports that couldn't be reproduced, and **not checked in game**: Shape readiness also counts add-on characters whose shape was never set, the character you open **[HA] Wardrobe** on keeps getting outfit updates when the scan misses her, and outfit updates move to the game's active thread if their current one stops. If an add-on character still says "The live appearance has not been observed", please send a report.

## 1.1.8

- New and **experimental: Venus refit** on the Wardrobe tab. Hex Appeal checks the outfit the selected character is wearing and says whether it already fits Venus Body for Damiane. **Refit outfit for VENUS** moves pieces made for another body (the vanilla body or an installed body mod such as DamiElf) onto Venus and pushes out clipping the piece wasn't designed with. Pieces already made for Venus are left alone. Each item is listed under **Outfit details** with its mod, the body it was made for and what changed.
- Refits go to a local DMM mod, **Hex Appeal - Venus Fits (local)**, made on your PC from your installed files. Enable it in DMM once, then remount and restart after each refit. The refit is built into the plugin; nothing else needs installing.
- **F9 → Settings → Outfit refit (advanced, experimental)** sets the refit range, the skin gap and optional tightening for outfits made on a bigger body that isn't installed. Changing them marks older refits, and **Refit all again with these settings** replaces them. A piece that no longer needs a refit goes back to its original.
- The refit is automatic and not tuned for every outfit, body mod or setup. Some pieces can still clip, sit loose or look stretched, especially rigid armour and cloth with physics.
- Spouse Overhaul **0.6.1** is now a verified version.

## 1.1.7

- Hexe Marie is built into Hex Appeal. She's listed under White Crow with her own Shape and Wardrobe profile: Height, Weight, Hide outfit, saved outfits and the **[HA] Wardrobe** Interact prompt. She's recognised as the boss and when Dusk and Dawn summons her as a companion.
- With **[01] VENUS** she takes the Venus body at her usual size. With **[02] Vanilla** she keeps her own body. On the Venus body her base underwear can be shown or hidden; her own body has none.
- Her Shape page uses the same layout and status line as the witches.
- Character packs can use 249 records, because Hexe Marie takes one of the 250 slots. A pack that defines her again is skipped, and the log says so.
- Checked with Dusk and Dawn 2.0.0: summoned White Crow, Maegu, Woosa and Hexe Marie companions keep their Shape and Wardrobe.

## 1.1.6

- Works with the Epic Games Store version of Crimson Desert 2.06.00. 1.1.5 recognised 2.06 only by the Steam executable, so on any other executable Shape, Wardrobe and the native **[HA] Wardrobe** stayed off. Hex Appeal now recognises 2.06 by the game's code. On the Steam executable, every address must still be the one checked in game. Other executables run with the usual "not verified" warning.
- The other fixed 2.06 addresses are also found by code signature: the animation upload, the native Interact menu hooks, its close handler and the focus menu callers. If one is not found, only the feature that needs it waits, and the log names it.
- If Hex Appeal cannot find a build's game addresses, Shape shows Checking until it sees a compatible animation upload. 1.1.5 showed Ready on such a build although shaping could not work.
- A player on the Epic Games Store version confirmed that Shape and Wardrobe work with this change.

## 1.1.5

- Supports Crimson Desert 2.06.00. Shape, Height, Weight, HEX, Wardrobe, Hide outfit, base underwear and the native **[HA] Wardrobe** work on the updated game. Hex Appeal finds the changed game functions by checked signatures and keeps the 2.05.01 layouts.
- On 2.06, Instant Surgery 0.9.6 no longer receives the game's animation uploads. Hex Appeal attaches to the game's checked upload itself and still uses Instant Surgery's shaping engine and presets. Shape and Weight show Ready once a supported character has been seen.
- The native **[HA] Wardrobe** opens through the game's own Interact group, so the Interact camera, depth of field and character hold work as before. Cancel restores the outfit and closes the native session.
- Reads 2.06's new game data tables for Wardrobe item names and icons, and its new character table for add-on characters.
- Supports DMM 5.3.2 and DMM Runtime 1.4.0 for mounted file checks and skin tone matching.
- Fixed Shape being skipped for a witch whose body another mod renames. On 2.06, Legion's Slider "No Underwear - NPCs" renames Sylvia's body to a copy written with capital letters, which Hex Appeal rejected. Prefab names and paths are now compared without regard to letter case.
- Body and appearance warnings show only on the witch they apply to, not on every character and add-on. A copy of the checked Venus body whose only change is its underwear no longer shows a warning.
- Two Reasons Body Physics: Instant Surgery's pose bridge does not run on 2.06 yet, so the physics handoff waits for updates to those mods. Shaping works without it.

## 1.1.4

- Fixed F9 and the native **[HA] Wardrobe** not appearing on some NVIDIA setups where NVIDIA's presentation layer (NvPresent64.dll) handles the game's frames. The Wardrobe preview opened, then closed because the editor stopped drawing. When the game's swapchain and its present queue report different devices, Hex Appeal now draws with the queue's device. Where they match, it draws exactly as 1.1.3 did.
- If Hex Appeal can't draw its menu, the log says why once, in a line starting with `[overlay] Not drawing:`. The log also records the device and present queue of the game's swapchain.

## 1.1.3

- The roster supports 250 add-on characters alongside the six witches. Packs of separate NPCs can use one F9 sidebar entry with a dropdown. Each NPC keeps her own saved Shape and Wardrobe.
- Pack manifests can set the initial Character patches checkbox with `#defaultEnabled`. The player's saved choice takes priority.
- Woosa & Maegu 1.0.1 appears as **Woosa & Maegu** in F9. Both characters remain selectable in the dropdown.
- On an unfamiliar Crimson Desert build, Hex Appeal checks the executable for the game functions its native features need. This runs in the background on each launch of that build. The lookup requires unique matches, valid address ranges and matching frame and HUD calls. Native features still require their usual runtime checks.

- Default witch outfit pieces in the equipment picker show whose outfit they come from again, for example "White Crow's default top". Hex Appeal's witch copies take the name of the item they duplicate. 1.1.2 left these labels out.
- If the previous log ends before Hex Appeal detects game graphics, F9 shows a dismissible Steam Overlay troubleshooting note when that overlay is loaded.
- On a Crimson Desert build Hex Appeal does not recognise, it uses no game addresses at all. Previously it could fall back to an older build's table internally; every feature already refused such builds.
- The log records when Hex Appeal sees the game's swapchain or frames. GPU, display, resolution, Frame Generation settings and graphics library versions are collected when you click **F9 → Log → Save report**.
- Character add-ons can use female player-class appearances. Separate packs add Naira, Nevra Yailar, Selvia, Rucchia and Alida. With **[01] VENUS** they get the Venus body, including Nevra Yailar's elf variant of the standard body. With **[02] Vanilla**, Naira keeps Damiane's original body as Sylvia does.
- Naira and Rucchia each have one F9 entry. Their alternate game records share Shape and Wardrobe settings by default. Untick **Combine instances** beside her name in F9 to choose a record and edit its settings separately. While combined, a **[HA] Wardrobe** preview shows on every loaded copy of her, and Cancel returns each copy to its own previous outfit.
- Shape and Wardrobe recognise characters the game loads as allies, which use the protagonists' actor class. Naira's records 1004236 and 412 load this way. The character you control is never edited.

## 1.1.2

- Removed the after-frame-generation drawing for DLSS and XeSS Frame Generation that came with the previous 1.1.1 upload. Some players reported the game not starting after that update. 1.1.2 is the 1.1.1 performance build without that drawing route.
- Hex Appeal no longer creates a test swapchain during startup. It skips it once it has seen the game create its own swapchain, and otherwise waits at least 30 seconds.
- The automatic log no longer lists loaded graphics libraries; F9 > Log > Save report still includes them. Graphics details in the log update once the game has created its swapchain.
- The log and saved reports name the exact build, for example "Hex Appeal 1.1.2 session (build 03923439)".
- A player who previously reported UI shimmer confirmed that the Nexus 1.1.2 build worked with DLSS enabled. The Steam overlay can still close the game during startup. Turn off "Enable the Steam Overlay while in-game" for Crimson Desert if it keeps happening.

## 1.1.1

- Reduced rendering and input overhead while F9 and Wardrobe are closed.
- Reduced repeated dependency checks, Wardrobe searches and NPC pose-buffer copying.
- Logs and saved reports include the graphics adapter, driver, resolution, Frame Generation settings and loaded graphics library versions.
- The Nexus upload also drew F9 and native [HA] Wardrobe on finished frames on DLSS and XeSS Frame Generation paths, and labelled default witch outfit pieces with the wearer's name. 1.1.2 does not include these.

## 1.1.0

- Improved F9 and **[HA] Wardrobe** rendering when Streamline or XeSS Frame Generation hands the game its swapchain. Hex Appeal uses the command queue associated with that swapchain and retries renderer discovery when no frames arrive.
- Native **[HA] Wardrobe** waits until its editor draws before hiding the game HUD. If the editor stops drawing, Hex Appeal releases the interaction and restores the HUD.
- Wardrobe retries outfit capture while characters load and recovers readable outfits from partially damaged profile files. If a saved part is unavailable, other slots can apply and the affected slot keeps its current item.
- The equipment picker keeps usable results while a catalog refresh retries. Mounted pieces can appear without an icon, and a fit advisory identifies pieces whose body fit needs checking.

## 1.0.9

- Hover a blocked control to see why it is unavailable. I show the mod or file Hex Appeal can identify, along with the specific check that failed.
- Wardrobe checks shared game hooks by what they do, so an unfamiliar mod or version can still use the same outfit and visibility controls.
- Outfit selection stays available while the game is getting ready. **Follow game** and **[CD] Vanilla** also work from **ALL CHARACTERS**.
- The Wardrobe editor retries when a character's live outfit is still loading. A rejected outfit change can retry without disabling Wardrobe for other characters.
- Wardrobe, visibility and the native interaction prompt identify characters directly from the game. Instant Surgery is required for Shape. Visibility choices save while the renderer is getting ready.
- Outfit changes initiated by Hex Appeal use the game's checked outfit routine directly. Other mods can still handle their own outfit changes.
- The Wardrobe editor shows its own status and retry messages. A missing Shape dependency is explained on the Shape controls.
- The panel has its own DirectX presentation path. ReShade drawing and the Two Reasons Body Physics handoff activate when their plugins are loaded and available.
- Hex Appeal attaches to Crimson Desert's own DXGI factory calls, leaving the shared factory table alone. This addresses the startup stack overflow seen with Steam Overlay enabled.
- Shaping can check the live body when a mount report is missing. Custom skin matching still uses DMM's mounted file routing.

## 1.0.8

- Increased the default text and panel size at 4K.
- Fixed a potential crash when increasing **Settings → Scale**. The panel uses the same font texture at every size and resizes when you release the slider.

## 1.0.7

- Fixed witch detection on some mod setups where **Shape** and **Wardrobe** showed Ready but could not find a witch. Hex Appeal now checks the witch's live appearance if the usual name lookup fails.
- Fixed a case where the native **[HA] Wardrobe** prompt never appeared. The interaction system now starts as soon as the game's interaction table is ready.
- Fixed **Hide outfit** and outfit switching getting stuck after Wardrobe opened. The fix was confirmed on Bari and Elowen.
- Fixed Wardrobe outfit switching and native prompts when Live Transmog or FAPS shares the same game update.
- Added a menu rendering fallback for setups where several mods share the graphics factory.
- Opening **[HA] Wardrobe** from a character's interaction prompts hides the game's HUD for the preview. The HUD comes back when the editor closes.

The first 1.0.7 test build resolved the witch detection report on the affected loadout.

## 1.0.6

- Added **Settings → Outfit update range** for outfit assembly, slot visibility and base underwear. It defaults to 45 m and goes up to 120 m for loaded characters. Set it to 0 to use the original update behavior.
- Expanded automatic Wardrobe discovery for mounted outfit items and refits. The picker uses available names and icons and flags pieces whose fit is unverified.
- Improved Wardrobe startup compatibility with Character Creator and Pywel Wardrobe. Hex Appeal retries when an active outfit hook is still being initialized.
- Supports the existing Woosa & Maegu add-on 1.0.0. Outfit range applies to enabled add-on characters too.

## 1.0.5

- Added optional character packs. Enabled entries appear beneath the witches and join **ALL CHARACTERS** for supported batch edits. **Settings → Character patches** shows each pack's own version and validation status.
- Add-on characters follow the core body mode and use the shared Shape and Wardrobe controls, with their own saved outfits and visibility settings.
- Native **[HA] Wardrobe** holds the character facing you during preview on checked game builds. The preview keeps the stock wheel and selector hidden, then releases the interaction when the editor closes.
- Added equipped-item SDK controls to the regular Wardrobe editor, including registered variants and visibility.
- Improved mounted equipment discovery, outfit restoration and slot visibility after an actor rebuild.
- Compatible replacement bodies keep their own shaping and underwear routes. If the base underwear mesh has been removed, Wardrobe disables its checkbox and shows why.
- Kept **[SO] Combat** read-only while Spouse Overhaul has combat gear active. Improved Barber assembly and startup coexistence with other DirectX hooks.

Spouse Overhaul hair or outfit parts can still flicker briefly during transitions. In a Maegu test, changing Height in photo mode shifted her hood until normal movement resumed.

## 1.0.4

- Added saved **[HA] Wardrobe** outfits. Edit them in F9 or use the witch’s interaction menu on supported game builds. Search stock and compatible mounted items by name, ID or tag, with names and icons from the game or mod data.
- Added per-slot preview, clear, save and cancel. The equipped parts stay saved when you hide a slot or the whole outfit.
- Improved switching between **[CD] Vanilla**, **[HA] Wardrobe** and available Spouse Overhaul looks. Saved outfits restore as the witch reappears, and a pending outfit assembly stays local to that witch.
- Saving in Spouse Overhaul’s Barber updates the **[SO] Barbers** outfit in Wardrobe. Loading a game save refreshes the look from that save.
- Empty Combat Gear slots stay empty during preview and combat wear. The Barber look comes back when the combat gear comes off.
- Improved detection of external underwear rules. The global preference hands over control for each affected witch, and Hex Appeal retains the other witches’ settings.
- Added optional **Settings → Skin tone** matching for a custom skin on Venus Body for Damiane. It covers supported witch face, collar and hand routes, starts off and takes effect after restart.
- Updated compatibility with Crimson Desert 2.05.01. Unverified dependency versions can still work when their required resources and native interfaces pass the checks.
- The Shape tab now shows when a saved change is waiting for the witch to appear.
- Added a bounded recovery attempt when a DXGI factory probe hits an access violation during startup.
- Grouped both body choices with automatic single selection in DMM and kept one shared ASI. Updated the optional SDK guides and source tools.

Known issue with Spouse Overhaul: hair can flicker briefly when opening Combat Gear or enabling Always Wear Gear.

## 1.0.3

- Added a Log tab showing feature checks, active mod names, mounted paths and relevant DMM merge or conflict entries. Reports can be saved or copied.
- Limited unsupported body routes to the affected witch. All witches applies to the supported bodies and preserves the others' saved profiles.
- Added manually selected Instant Surgery presets to the HEX slot and improved detection of scoped external underwear removers.
- Reworked Wardrobe outfit hide and restoration around delayed rebuilds. It can switch between Default and a recognized Spouse Overhaul barber outfit, with the visibility preferences kept separate.
- Kept the verified default outfit parts when a spouse unloads or changes actor. Wardrobe checks the new actor’s live outfit records before offering a switch.
- Gave Vanilla witch underwear separate stock texture paths so Damiane can use White Pearl without changing how the witches' underwear looks.
- Kept DMM's shared ASI and both body choices in one player download. The SDK includes the existing provider API and updated guides.
- Added an optional local skin setup to the source tools. It can match brightness without copying textures or isolate game or user-supplied albedo locally.

## 1.0.2

### Player download

- Fixed DMM import grouping: VENUS and Vanilla stay inside one Hex Appeal group.
- Set the package, body options and ASI version to 1.0.2. The plugin now has Windows file/product version metadata too.
- Clarified clean installation after removing the archived package, while preserving saved settings.
- Retained the tested body resources, shaping and Wardrobe functionality from 1.0.1.

### Wardrobe SDK download

- Updated package verification and installation guidance. The public API and examples are unchanged.

### Source download

- Corrected the archive builder, added manifest-layout assertions and recorded actual DMM import/mount results.
- Added plugin version resources and an offline check for the displayed version.
- Updated beginner installation and upgrade documentation.

## 1.0.1

### Player download

- Corrected the archive import layout so DMM keeps VENUS and Vanilla inside one Hex Appeal group. Runtime and game resources are unchanged by this packaging correction.
- Clarified the 1.0.0 upgrade cleanup: keep saved settings, remove obsolete package/plugin copies, then select one current body option and mount.
- Added [01] VENUS and [02] Vanilla in one download, sharing the F9 runtime. Enable one body choice.
- Vanilla midpoint preserves each witch's original body, scale and customization. Venus Body for Damiane can stay installed for Damiane.
- Isolated witch boots from Damiane Armor Refit Pack; isolated original Vanilla bodies and underwear from shared body/armour replacements.
- Added complete body prefab lookup and definition resources, fixing the world-load crash and invisible witches found during private testing.
- Expanded preset discovery through DMM's configured storage, active source paths, portable locations and Instant Surgery folders. Nested/renamed presets and manual file/folder paths are supported.
- Kept baseline/FLAT, independent Height/Weight and Wardrobe available when their requirements pass, even without Hex's Hentai Preset. Vanilla does not require Venus Body for Damiane.
- Corrected proportion-slider padding and full track backgrounds, visibility labels, centred witch names and warning glyphs.

### Wardrobe SDK download

- Added optional OutfitPolicy v1 and HA_REPLACE_BASE_UNDERWEAR. The original ABI tables remain unchanged.
- Added replace_base_underwear definitions, capability checks and rollback in the generator/helper.
- An owned custom outfit can suppress natural base underwear without changing the saved user preference. Hide outfit can keep custom underwear; Hide base bra & panties hides its linked controls.
- Expanded ownership, restoration and unsupported-runtime tests, beginner guidance and complete implementation examples. Custom assets still need their own rendered checks.

### Source download

- Corrected the player ZIP builder and added checks for the main manifest beside its single folder. Documented actual DMM import and upgrade results.
- Included the complete original runtime, SDK, tools and source tests for these changes.
- Added original-game resource builders/validators and dual-choice packaging with tested-resource allowlists.
- Updated body-choice, missing-dependency, SDK, installation and verification documentation. Downloaded dependencies, private research/permissions, compiled plugins and game model outputs remain excluded from source.

## 1.0.0

First Nexus release.

- Applies the separately installed Venus Body for Damiane (Human or Elf Body) to the witches, with independent HEX / baseline / FLAT top and bottom shapes, all nine combinations, continuous blends and automatic saves.
- Independent Height and Weight. Weight needs no outfit mod.
- Seven appearance patches and forty checked default outfit refits.
- **Hide outfit** removes recognised default clothing, hats and footwear. **Hide base bra & panties** is a separate control.
- Per-witch and All witches settings, the F9 panel, input blocking, Minimise and quick-panel pins.
- The Wardrobe SDK for outfit creators, with an optional outfit visibility extension and separate clothing and underwear flags.
- Dependency checks that keep unknown but readable versions usable with a warning.
