# Hex Appeal 1.2.3 verification

1.2.3 is 1.2.2 with runtime changes after a player's report. It was checked on Crimson Desert 2.07.03 (Steam build
27471360, executable build 6b2386b5). The body options, the forty default outfit refits, the character packs and the
Wardrobe SDK are unchanged. Nothing in the drawing code changed.

## What changed in the runtime

- Wardrobe calls the game's outfit function by running its first instructions itself and joining the game's code after
  them. 1.2.2 could only join at +15 and refused if another mod had changed anything from there to +44. 1.2.3 can also
  join at +20, +31, +39 or +44, after the other mod's hook, where enough of the code is still the game's own: at least
  ten bytes, or the whole call to the game's stack check at +44. An address inside another hook is too short to look
  like that.
- When the function can't be used, the message in Wardrobe and an "Outfit function" line in Save report say what is on
  it.
- The files behind Hexe Marie's and add-on characters' VENUS body and skin matching wait up to two minutes for DMM's
  file list, instead of about 1.5 seconds. Files that are served but don't match still end the wait after 1.5 seconds.
- The Wardrobe editor's reason for waiting is dropped once the character hasn't been seen for a while.
- One block of memory near the game's code is kept for hooks from the start, and a failed animation upload hook gets 15
  more tries, a second apart.
- Each plugin that isn't on the tested list is read and logged once. The Shape tooltip leaves out a repeated sentence.
- Crimson Desert 2.07.03, Instant Surgery Remake 1.0.4, Character Creator 9.1.51 and Spouse Overhaul 0.7.1 are on the
  tested list. Spouse Overhaul has its own row in Settings.
- A version that isn't on the list shows Checking, then Verified once Hex Appeal's own check passes: Instant Surgery's
  shaping functions pass their self-check, Two Reasons Body Physics takes a shape, the outfit and underwear checks pass
  with Character Creator or Spouse Overhaul loaded, the preset is read, or a character who wears the body takes a shape.
  A failed check, or one that can't be done, brings the version warning back. The controls stay usable either way. An
  installed plugin the game hasn't loaded shows Not loaded, and bodies mounted during the game ask for a restart. Skin
  matching still needs Venus Body for Damiane 2.6 or 2.7. The results aren't kept between sessions.

## Offline

- `runtime/tools/verify.py`: 25 of 25 checks passed for the release binary. The 58 helper tests passed.
- `game_signatures_tests` on the 2.07.03 executable: 36 of 43 addresses by signature; the other 7 are learned in game.
- Outfit function, with the release code outside the game:
  - 68 of 68 arrangements of other mods' hooks around Heroine of Pywel's own were accepted, including the 30 that 1.2.2
    refuses with the message the player saw.
  - 6,700 arrangements of one or two hooks, each tried with 30 random addresses, gave no wrong joining point. 316 were
    refused, all of them two hooks that together leave too little of the game's code.
  - A search through every place, padding and worst-case address of one or two hooks, in 30 known forms, found no wrong
    joining point. With three hooks written over each other, ten bytes would have to match by chance.
  - The tests catch 21 deliberately weakened versions of the rule and 11 broken versions of the calling code.

## In game

On Steam 2.07.03 with [01] VENUS, DMM 5.6.5 (DMM Runtime 1.4.2), Instant Surgery Remake 1.0.4, Character Creator 9.1.51,
Spouse Overhaul 0.7.1, Dusk and Dawn 2.0.04, Heroine of Pywel 2.7.3 and Live Transmog, on 25 December 2026. Two Reasons
Body Physics wasn't installed. The VENUS body file came from a test body mod that isn't on the tested list, not from
Venus Body for Damiane as released.

The release binary, `8854f637`, with those mods except the test plugin below: 43 of 43 addresses found and 2.07.03
recognised, every feature Ready, and Wardrobe joined at +15 beside Live Transmog's hook. Crimson Desert, Instant Surgery,
Character Creator, Spouse Overhaul and Hex's Hentai Preset showed Verified. The test body did a second after Elowen took
her shape. The log and the saved report have no version warning and no error. Elowen's hat was taken off in the Wardrobe
editor, saved, put back and saved again. Her saved outfit and shape were the same afterwards. An almost identical build,
`ae64f1d9`, also returned the outfit with Cancel. It didn't have 2.07.03 on the list and showed it as Verified by its
own check.

An earlier 1.2.3 build, `56e8ea19`, has the same code for joining the outfit function. It ran twice. With the mods above
it joined at +15. With a test plugin that puts a 14-byte jump at +10 of the outfit function, it joined at +31, and 600 of
the game's own calls went through that plugin's hook. Taking the hat off, putting it back, Apply and save, and Save report
worked in both. Cancel was used in the first. VENUS bodies loaded for Lauren, Tina and Dalia in both, and for Ella in the
second.

Before those, test build `b390d293`: 43 of 43 addresses found, every feature Ready, Wardrobe joined at
+15 with Live Transmog's hook on the function's first bytes, Elowen's saved outfit applied, a piece taken off in the
editor and put back with Cancel, and VENUS bodies loaded for the add-on characters Lauren, Tina and Dalia. Its first
launch closed a second after starting, in Master Looter 1.6.72 (`MasterLooter.asi`), as had happened here once with
1.2.2; the next launch ran normally.

A test build that also held DMM's files back for 8 seconds, with a test plugin putting a 14-byte jump at +10 of the
outfit function (15 bytes changed): Wardrobe joined at +31, Elowen's hat was taken off, saved, put back and saved again,
and VENUS bodies loaded for Lauren, Ella, Tina and Dalia after the wait.

After these two, the rule that picks the joining point was made stricter: the test builds could pick a place inside another
mod's hook when several hooks were stacked and an address in them happened to look like the game's code, which could crash
the game. `56e8ea19` and the release have the stricter rule.

Not checked: importing the ZIP through DMM, a version check that fails in game, the setup of the player who reported the Wardrobe message, the memory and retry changes against a real
failure, Hexe Marie and skin matching with a slow DMM, Venus Body for Damiane 2.6 and 2.7 as released, the Epic Games
Store build, [02] Vanilla, Instant Surgery 0.9.6, Two Reasons Body Physics, plugins kept outside `bin64`, SDK providers
in game, and earlier game versions (their layouts are kept).

Runtime SHA-256: `8854f637a8cdedb317b094c9e23973a2d7f4f24904d844216c0eda74cbece0cf`
