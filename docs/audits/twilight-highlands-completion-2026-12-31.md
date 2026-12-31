# Twilight Highlands server follow-up

| Follow-up | Verified server result | Commit |
|---|---|---|
| [Saurfang and the legacy Citadel routes](twilight-highlands-saurfang-and-legacy-citadel-2026-12-31.md) | The four base English fields of 26798 match the local Legion localization. Both archived Citadel variants retain their saved turn-ins alongside the documented active variants. | `ca44e0a7a` |
| [Signal the Attack](twilight-highlands-attack-signal-2026-12-31.md) | Both original quest items reached their tower credit and native Four Heads handoff. | `a3dfd072d` |
| [Blast Him!](twilight-highlands-blast-him-mortar-2026-12-31.md) | The encounter showed the warning, missed the boss outside its radius and damaged it inside. The pet final blow still led to Fergus's reward. | `cdf37d085` |
| [Reprisal and Off The Wall](twilight-highlands-skyshredder-assault-2026-12-31.md) | The moving-deck transfer, full 80/12/4 assault, Patch's shore transfer and all three follow-up acceptances passed. | `763513a6b` |
| [Aiming High](twilight-highlands-aiming-high-2026-12-31.md) | The cannon launch, moving-deck acknowledgment, personal charge, detonation, reward and next-quest eligibility passed. | `332423a0d` |

The canonical worldserver applied the matching migrations, reached readiness and exited gracefully with status 0. The installed executable SHA-256 is `05B4E97A4DB611DB2E9D8AFF092F355E5819BEFFDB0250D482DAA157682FA7B5`. Its link map SHA-256 is `24D360F95C8BCF9C6B340D2689083F3A66DD9BD0EAEE409A4897E592A2E82A91`. The final-link map identifies the actual spell, map, transport and Twilight script objects. Live database reads confirmed the attack-phase counts, rounds, shore prerequisites and new script bindings.

The passing native checks and final startup produced no changed crashes or appended errors, warnings or assertions. The existing mixed DBErrors log was preserved. The isolated database shut down with exit status 0 after its 14 test reward receipts were removed and their absence verified. The verified archive under `build-extractors/bin/Release/fixed/2026-12-31-twilight-finish` preserves 289 diagnostics, including earlier failing probes and the corresponding repaired runs. The diagnostics manifest SHA-256 is `75B620ED691B7C751A7C68D94C80DBB7B9222D4E0CE95810C058B0B29402A909`.

Cleanup retired 23 obsolete files and reclaimed 1,055,802,306 bytes. The local retirement manifest SHA-256 is `C9482CE26F3759205740BCA878C1793F9122235D1F7D4A4A42FCF225D35862AC`. The two recent rollback pairs, final-link inputs, canonical runtime, configuration and historical diagnostics were retained.

Client traversal remains to be checked for the reconstructed travel, gunner controls, fireworks, mortar warnings and blast-assisted escape. The native tests exercised server movement and quest progression.
