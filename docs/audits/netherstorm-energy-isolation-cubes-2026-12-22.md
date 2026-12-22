# Potential Energy Source (10239)

Morran offers this quest after 10343 and unlocks 10240 on reward. Its original objective 252494 requires ten Energy Isolation Cubes 28564. All 41 shared Coruu placements use chest 183945, lock 57 and loot template 20053. The local TDB 735.00 world archive records one quest-only cube per successful opening at 100%. The working world data used 99.2503% and had no abandonment quantity for the cube.

The shared quest chest gate now admits a player who still needs a cube for quest 10239 at the original Coruu placements. The migration restores one guaranteed cube per eligible opening and makes the native abandonment handler remove up to ten cubes. The original placements, opening spell, lock, loot count and quest chain are preserved.

## Server verification

`NativeNetherstormCubes.cpp` uses the real questgiver, world placements, item storage, quest abandonment and reward handlers. In the expected failing baseline a player without the quest opened a consumable cube and a player who had collected a cube retained it after abandoning the quest. The harness independently checked the original loot odds before setting the baseline roll to 100% in its private database for deterministic abandonment testing.

The repaired server rejected an opening by an ineligible player without consuming the shared cube. The quest holder then received one item at the same placement. The test covered duplicate loot requests, a spare cube opening after completion, abandonment with one and ten items, reacceptance, reward consumption and admission to 10240. An isolated data check applied the migration twice and verified the original loot source and all 41 placements.

The native test and full Release linker maps both identify the repaired `GameObject.obj` as the implementation of `QuestLootChest::IsUnavailable`. The promoted `worldserver.exe` SHA-256 is `FA15BB33BCE666067D5F77B6601B1A2F00AA34AA3C2CA2F1A8882BB0F051692E`. The canonical server applied the migration, reached readiness and shut down gracefully with exit code 0. A live readback confirmed the released migration hash, loot odds, objective and cleanup quantity, original placements and quest links.

The final native and canonical runs produced no new crash reports or unexplained diagnostic entries. The earlier fixture attempts exposed missing fixture prerequisites and an insufficient object update interval. Both were corrected before rerunning the expected baseline and the repaired regression. The existing mixed `DBErrors.log` retained its SHA-256 `CA9B56AFAE3229E47F3C294451B432A77F615D5FEB23F9D722B6F9A486E27DBC`.

The local archive `build-extractors/bin/Release/fixed/2026-12-22-energy-isolation-cubes/` contains 181 diagnostic files. The diagnostic manifest SHA-256 is `C4B65DBA30A1FD579EAACAF66431B7AB1287844C1D11F746E58FA6E0CE3E87C4`. Thirteen temporary build outputs and superseded rollback files totaling 738,114,012 bytes were then removed. The deletion manifest SHA-256 is `844D0E660625D8067ED9BE59447204DAB9247E4DBDB4D62ACE84ADB75A6D29B7`. After cleanup, 216 protected files and 102 archived patrol diagnostics matched their recorded hashes. The newest two rollback copies and the ongoing Elemental Power Extraction test build are available.

## Client verification

Client checks remain open for the Coruu chest highlight, opening animation, two players using shared placements, the visible ten-item counter and Morran's turn-in.
