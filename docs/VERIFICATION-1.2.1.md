# Hex Appeal 1.2.1 verification

1.2.1 is 1.2.0 with runtime changes for Crimson Desert's 10 December 2026 update (Steam build 27279318, executable build
6b196c20). The body options, the forty default outfit refits, the Wardrobe SDK and the character packs are unchanged from
1.2.0.

## What changed in the runtime

- The update strips the class information Hex Appeal used to recognise the actor manager, the actor list, the player,
  other characters, the character control, the customisation controller and the appearance table. Signature lookup now
  defers those seven and learns them from the running game once the world is up, by structure and back-pointers.
- The animation upload's palette index, draw stream, mesh record size and part record size are read from the upload's
  own instructions at startup instead of 2.06's fixed values.
- The outfit update range is measured from the character the player steers (the control marks F.A.P.S uses), not from
  the manager's player slot, which stays on Kliff while Damiane or Oongka is played.
- The [HA] Wardrobe row is offered to every cached interaction list of a witch that holds the game's Interact entry
  when some of the builder's call sites can't be found (they moved into the protector's mutated code).
- The 10 December 2026 update (executable SHA-256 9a3c2ea9...), Instant Surgery Remake 1.0.3 and Two Reasons Body
  Physics Remake 1.0.3 are verified versions; the two missing alternative Interact builders are logged as a note there.
- The Interact preview reads the menu layout from the code at the choose call site (group lists +0x218, rows of 0x80
  bytes, selection +0x2a4, open group +0x2a6 on this build) and accepts the commit function's larger frame.

## Offline

- `runtime/tools/verify.py`: 25 of 25 checks passed for the release binary.
- `game_signatures_tests` against the update's executable: 36 of 43 addresses by signature; the other 7 are the classes
  learned in game. `ia_alt0` and `ia_alt3` are not found on this build; neither the row nor the preview needs them.

## In game

Test builds from this source ran on the 10 December 2026 update with [01] VENUS, Instant Surgery Remake 1.0.3, Two
Reasons Body Physics Remake 1.0.3 and DMM 5.6.0. Checked on Elowen and Lyselia, playing as Damiane and as Kliff: Shape,
Weight, the HEX preset, saved outfits, outfit switching, Hide outfit, base underwear, the [HA] Wardrobe Interact row and
the Interact preview (entered and left the game's Interact mode cleanly). Neither witch was walking about, so the hold
was only seen to engage.

This exact release binary started on the update with [01] VENUS, learned all seven classes from the live game, found 43 of 43 addresses and recognised the build as Steam's 10 December 2026 update. Shape, Weight, Wardrobe, base underwear and the HEX preset reported Ready, the Interact preview routing installed, and F9 > Settings > Dependencies & paths showed the game as verified.

Not checked in game with 1.2.1: [02] Vanilla, Instant Surgery 0.9.6, the character packs, Hexe Marie, add-on
characters, and earlier game versions (their layouts are kept unchanged).

Runtime SHA-256: `1dd1ec423b42ff1bfb29973e55cff7ba304e978c304ebf51f0e6b5f1f43bc860`
