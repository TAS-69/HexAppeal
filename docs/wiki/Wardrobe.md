# Wardrobe

Open **F9 → Wardrobe**, choose a witch and pick a look. **[CD] Vanilla** uses her mounted default outfit. **[HA] Wardrobe** is the look you equip and save in Hex Appeal.

Choose **Edit [HA] Wardrobe** to preview and equip items. On supported game builds, look at a witch and hold the game’s focus key (**Ctrl** by default). Use the key shown beside **[HA] Wardrobe** in the outer interaction prompts. Search by item name, ID or tag, then select an item to preview it in its slot. **Apply and save** keeps the new look active. **Cancel** returns to the previous outfit. **Clear all slots** clears the preview after you confirm.

DMM adds the option to the game when it mounts a Hex Appeal body option. If it isn't there, look at the Wardrobe tab: it says if DMM hasn't added it. In that case update DMM, keep one option on, mount again and restart. If the tab says nothing about it, please send **F9 → Log → Save report**.

Opening Wardrobe from the interaction prompts hides the game HUD while you preview. The HUD returns when you close the editor.

The picker reads stock equipment from your installed game. It also looks for compatible items registered by mounted outfit mods. Names and icons come from the available game or mod data. The game resolves the saved part names against the current mount. If a part is unavailable after changing mods, Wardrobe reports its name and keeps the current outfit. Replace or clear that slot to use the rest of the look.

Use **F9 → Settings → Outfit update range** to change how far away outfit swaps and visibility updates run. The game must have the character loaded. A wider range can include more characters, including ones outside the camera view.

## Barber and Combat

**Follow game** leaves outfit changes with Crimson Desert and Spouse Overhaul. **[SO] Barbers** appears when Hex Appeal can match the saved Barber slots or recognise the equipped look on the spouse. Saving in the Barber refreshes that profile. Loading a save uses its own Barber look.

**[SO] Combat** appears in Wardrobe while Spouse Overhaul supplies the active combat look. The outfit selector is disabled during this time. Use Spouse Overhaul to edit combat gear or set **Always Wear Gear**. Your previous Hex Appeal profile is available again when Spouse Overhaul releases the combat look. Empty combat slots stay empty in preview and when wearing combat gear.

## Outfit providers

A provider registers the actual mod title, or `Mod Title / Outfit Name` when one mod supplies several outfits. Wardrobe shows only the choices, toggles and variants that provider supports. Shared resources may use global controls. Right-click supported options to pin them individually.

Provider assets stay in the separate outfit mod. Use the SDK for authored controls and variants. Equipped parts can also be saved without a provider. Fit and materials still depend on the mounted outfit, rig and body.

Unavailable providers retain their saved selection and wait. Older built-in outfit choices also remain saved as unavailable. Choose **[CD] Vanilla** to return to the mounted original outfit.

## Base underwear

**Hide base bra & panties** controls the game's combined base underwear part. Compatible SDK outfits can also follow this choice while retaining their individual saved garment preferences.

**Allow external control (all witches)** is on by default. Hex Appeal defers on each witch where it detects a mounted remover or a rule keeping the exposed base part hidden. The other witches still use their own Hex Appeal visibility settings. Wardrobe shows the mod's name when it can identify the source.

Untick the box to give Hex Appeal control for all witches. With **Hide outfit** on, unchecking **Hide base bra & panties** can show the existing base part. With the outfit on, its normal coverage rules apply. A base mesh removed by the mount can only show again if the mount supplies it. Rechecking the box hands control back wherever an external rule is detected. Your per-witch hide settings stay saved.

The switch cannot remove geometry embedded inside another mesh or reconstruct omitted skin. Outfit-specific removal needs independently addressable parts, authored alternatives or a checked provider renderer. See [SDK asset patches](SDK-asset-patches.md) and [advanced examples](SDK-examples.md).

## Venus refit (experimental)

The **VENUS REFIT** block on the Wardrobe tab checks the outfit the selected character wears, about a second and a half after it changes. It either says the outfit already fits Venus Body for Damiane or how many pieces need a refit. **Outfit details** (collapsed) lists each item with the mod it comes from, the body it was made for and what a refit would change.

**Refit outfit for VENUS** fits the pieces that need it. For each piece Hex Appeal finds the installed mesh, works out which installed body it was made for (the vanilla body or a Damiane body mod such as DamiElf), moves it from that body to Venus and pushes out any clipping it wasn't designed with. Pieces made for Venus, and pieces that hang loose, are left alone. Gloves, boots and armour that are meant to sit inside the body, where the game hides the skin, keep that depth.

Refits are written to a local DMM mod, **Hex Appeal - Venus Fits (local)**, made on your PC from your installed files. Enable it in DMM once, then remount and restart after each refit. Refitting again replaces earlier refits; disable or delete the mod in DMM to undo them all. If an outfit mod is updated after a refit, **Outfit details** shows "made from an earlier version of this piece"; if the new piece fits Venus by itself, it shows "an older refit is still installed" and the button reads **Remove older refits**. Either way, refitting again brings the local mod up to date. The witches wear this body in **[01] VENUS**; with **[02] Vanilla** they keep their own bodies, so refits only change Damiane.

This is experimental and automatic. It isn't tuned for every outfit, body mod or setup, and some pieces can still clip, sit loose or look stretched, especially rigid armour and cloth with physics. Range, gap and tightening are under [Settings](Settings-and-paths.md).

## Hide outfit

**Hide outfit** changes visibility for equipped clothing slots. **Outfit slots** also lets you hide one slot at a time. Both controls leave the equipped and saved part IDs in their slots. While **Edit [HA] Wardrobe** is open the clothes show even with **Hide outfit** on, so you can see what you're picking, and hide again when you close it. Slots hidden one by one stay hidden. The outfit status says when **Hide outfit** is what's hiding them. Base underwear stays separate. See [Hide outfit](Outfit-Visibility.md) and [provider setup](SDK-Outfit-Visibility.md).
