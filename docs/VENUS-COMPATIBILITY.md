# Venus Body for Damiane: Human Body compatibility

The refreshed **1.0.0** release recognizes both the **Venus Body for Damiane 2.6 Human Body** and **Elf Body**, including the runtime and build/preflight tools. Enable one variant in DMM. This support was introduced in development 0.5.7 and is retained in the 0.5.8 release source.

## What matches

Both original downloads contain 13,740 primary vertices and 25,158 faces. Their body and hand vertex records, skin weights, palette and stored detail-level layouts match. Their physics files are byte-identical. Only the head geometry differs; the Elf option also supplies a separate cloak shrink-rule patch.

The refitter deliberately ignores target head displacement. Both variants therefore supply identical refit control data. The existing forty default-garment outputs and seven appearance patches remain unchanged. No new body or outfit asset is generated or bundled.

The adapter recognizes both original hashes and names the detected variant. Manual paths accept either. The source/preflight tools allow exactly one selected Human or Elf variant and validate it against the shared refit baseline. Other readable versions retain the existing soft-warning policy; an unknown body's static refit compatibility still needs a geometry review.

The game prefab reads `phw_00_nude_00_0001_damian.pac`. Earlier guards also required a `cd_phw_...` alias, which Venus Body for Damiane itself does not install. The current runtime requires the actual primary route and checks the alias only when present. A clean Human or Elf installation does not need an unrelated mod to supply that filename.

## Version 2.7

Both 2.7 downloads were compared with the matching 2.6 ones across all twelve stored mesh levels. Vertex and face counts, face indices, positions, skin weights and UVs are identical, and so are the physics files. Only the stored normal and tangent bytes differ. Refit control data, the default-garment outputs and existing local refits therefore stay as they were. Elf Body 2.7 ran in game with Hex Appeal 1.1.9's test build; Human Body 2.7 was compared offline only.

## Checks

- Original Human/Elf resources compared without modifying either download.
- Human Body served through both aliases in isolated DMM-manifest fixtures; automatic and manual detection passed.
- Five variant/preflight regression cases passed, alongside the existing helper suite.
- Actual Instant Surgery native checks passed all nine combinations, zero VENUS identity error and zero HEX/HEX equivalence error, plus independent proportions.
- 121 CPU skinning comparisons across eleven native poses and all populated stored detail levels passed. Body/hand positions were identical between Human and Elf; results were finite.
- All 21 runtime checks passed on the corrected development build with Human Body mounted, including primary-only and optional-alias fixtures. The separate preferences test also completed in that run.

On 17 November 2026, Human Body was mounted without the Elf cloak patch and checked live on Elowen in her cabin. All nine exact top/bottom combinations applied visibly on the original external Dancer outfit. The dress followed the shape changes, and no new transparent areas or pale blotches were visible in the close front/oblique samples. Default → Dancer switching worked in both directions. Her refitted default robe also followed FLAT/FLAT and HEX/HEX, including minimum Height (-10%) with maximum Weight (+100%) selected independently.

These are close idle-view checks on Elowen, not acceptance of every witch in motion, every camera angle, every detail level or every outfit. The existing minor clipping and intermittent-material limitations still apply. The Human live test used runtime `9767b1c04624d9225e03b0db74a702a13936eb382b582283bef5e222674ee6a1`. The following label-only rebuild, `4a83d8013abf9ebc355caae9cb268b9b34e9dcffbafeabb45c8f9bd826cb0c87`, changed the remaining Settings label to “VENUS Body” and passed all 21 offline runtime checks. A later combined-install launch used that build with Elf restored; an updated Character Creator triggered an old appearance-version gate before Dancer could switch.

The subsequent compatibility correction keeps unverified appearance-mod versions usable with a warning and checks their hook chains separately. Runtime `de392658026ea59427df2adc0998f51fceb12904f14648caed0bb4f04dbd33c2` passed all 22 offline runtime checks and all 34 helper tests. Windows initially blocked the separate preferences executable with error 225; a standard rebuild of its unchanged source later passed and the full suite completed. With Elf Body restored, the same runtime passed saved Dancer restoration and automatic Black → White → Black refresh on Elowen using the main entry's local references. The Human results above retain their original binary and scope.

After testing, Elf Body, the ear-mod selection and the exact saved Hex Appeal settings were restored. No game save was restored or edited. Those Human-session checks preceded the refreshed public 1.0.0 package. Its version-stamped rebuild receives separate offline verification; the Human live evidence retains the hashes and limits above.

## Installation conflict

**NaiK Elf Ears V3 — Original Damiane Body** replaces a complete body. It can win the served route even while Venus Body for Damiane is enabled. Selecting Human also invalidates a file-priority choice tied specifically to the Elf variant. Check the active file winner after switching, or disable the competing original-body replacement for a Human setup. Merely enabling Venus Body for Damiane is insufficient.

Both variants remain separately installed dependencies. Their PAC/HKX files and the Elf cloak patch are not copied into Hex Appeal. Geometry comparison does not change the licence or permission scope described in [dependency use and credits](../DEPENDENCIES-AND-REFERENCES.md).
