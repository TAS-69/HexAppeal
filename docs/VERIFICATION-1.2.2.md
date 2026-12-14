# Hex Appeal 1.2.2 verification

1.2.2 is 1.2.1 with runtime changes after player reports and Crimson Desert 2.07.01 (Steam build 27311695, executable
build 6b1b65c1). The body options, the forty default outfit refits and the character packs are unchanged. The Wardrobe
SDK has the same API with updated guides.

## What changed in the runtime

- `characterInfo` and `ia_records` had bytes in their signatures that only Steam's link of the game has, so 1.2.1 stopped
  on the Epic Games Store build. Both are replaced. A reference may match in several places if all name one address.
- The classes the game hides are learned from people who are really drawn, checked through their renderer, without
  needing the main player slot or eight alike characters, and without the 30-minute limit.
- DMM Runtime 1.4.2 (DMM 5.6) is supported for the private files behind Hexe Marie's and add-on characters' VENUS body and
  skin matching. In a runtime Hex Appeal doesn't know, the same place is found by its code and checked before use.
- A slot hidden by Hide outfit is remembered for the slot, not the piece in it, so a piece put on meanwhile shows again.
- The [HA] Wardrobe editor shows clothes with Hide outfit on.
- The game, DMM's files and other plugins are found from the running game, not from the plugin's own folder.
- The panel says when a version is being learned, what is missing, and when DMM hasn't added the [HA] Wardrobe option.

## Offline

- `runtime/tools/verify.py`: 25 of 25 checks passed for the release binary.
- `game_signatures_tests` on the executables of 2.07.01 and the 10 December 2026 update: 36 of 43 addresses by signature;
  the other 7 are learned in game. It also refuses any signature with a byte the linker chose, and resolves a relinked
  copy of 2.07.01 to the same addresses. 1.2.1's signatures fail both tests.
- The lookup in DMM's runtime was checked on the real 1.4.2 file and on made-up files.

## In game

On Steam 2.07.01 with [01] VENUS, Instant Surgery Remake 1.0.3, Two Reasons Body Physics Remake 1.0.3, DMM 5.6.3 and Dusk
and Dawn 2.0.04, on 13 December 2026.

The release binary: learned all seven classes while the save loaded, found 43 of 43 addresses, showed every feature Ready
and the game as Verified, applied Lyselia's saved outfit, and loaded Hexe Marie's VENUS body.

Test builds from this source:

- Lyselia: Hide outfit on, outfit changed and changed back, Hide outfit off. A slot that was still off was shown again.
- Lyselia and Alida: clothes visible in the editor with Hide outfit on, hidden again after Cancel.
- Alida (character pack): VENUS body, Shape, base underwear and outfit changes, with two copies of her loaded.
- Lyselia, Bari and White Crow: the [HA] Wardrobe option beside Interact, the editor, and the preview hold. Bari was
  walking about, stood still for 30 seconds and walked on afterwards.
- White Crow and Hexe Marie: VENUS body seen with the outfit hidden, and Shape active.
- Witch skin match with a custom Damiane skin: 41 characters prepared, Lyselia's and Alida's files loaded.

Not checked: the Epic Games Store build, [02] Vanilla, Instant Surgery 0.9.6, plugins kept outside `bin64`, the notice for
a missing [HA] Wardrobe option (it's in place on the PC used), SDK providers in game, and earlier game versions (their
layouts are kept).

Runtime SHA-256: `375d46611de27cb39ada02881d2046f6d64dccad2deb0ab2e7b26f6e6a653408`
