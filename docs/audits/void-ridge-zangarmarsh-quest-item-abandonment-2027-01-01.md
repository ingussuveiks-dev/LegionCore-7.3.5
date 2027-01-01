# Void Ridge and Zangarmarsh quest item abandonment

Four Hellfire Peninsula and six Zangarmarsh quests had quest-only creature loot and empty native drop slots. Migration 05 registers each original objective item and count when the template still has empty slots.

| Quest | Item and count | Loot creature entries exercised |
|---|---|---|
| 9728 A Warm Welcome | 24280 ×30 | 18086 and 18089 |
| 9830 Stinger Venom | 24485 ×6 | 18133 and 20198 |
| 9842 The Sharpest Blades | 24493 ×10 | 18131 and 18285 |
| 9846 Spirits of the Feralfen | 24497 ×10 | 18113 and 18114 |
| 9896 Blacksting's Bane | 25448 ×1 | 18283 |
| 9898 Nothin' Says Lovin' Like a Big Stinger | 25448 ×1 | 18283 |
| 10230 The Battle Horn | 28562 ×1 | 16978 |
| 10294 Void Ridge | 29161 ×40 | 17014 |
| 10450 Bonechewer Blood | 30327 ×12 | 19701 and 16876 |
| 10834 Grillok "Darkeye" | 31529 ×1 | 19457 |

Void Ridge drops one to three shards per loot roll. A final bundle can produce 41 or 42 shards in bags. The existing native drop quantity zero selects whole-stack cleanup on abandonment and reward. The 40-shard objective, quest flags, and both original loot rows retain their existing data. The probe verifies the original bundle range, then uses its maximum roll in the private loot table to exercise the 42-shard case reproducibly. It visits and loots the attackable 17014 placements at Void Ridge.

## Native verification

`NativeVoidRidgeZangarmarshQuestLoot.cpp` exercised acceptance, corpse loot, abandonment, retry, and reward on map 530. The original-data counterfactual reproduced retained loot on abandonment for all ten quests and retained surplus after the Void Ridge reward. The repaired test ran the migration twice. It verified the original quest thresholds, removals after abandonment and reward, and ordinary player and pet killing blows.

The Horde player took the real Mysterious Tome from a corpse, accepted Decipher the Tome from the item, and completed the handoff to The Battle Horn and Bloody Vengeance. The Void Ridge reward opened From the Abyss and issued its original item. Bonechewer Blood opened the actual delivery from Vurtok to Apothecary Zelana, who consumed the item. The Zangarmarsh routes tested the handoff through Warden Hamoot, the eight original Marshlight Bleeder kills before The Sharpest Blades, and the original totem issued for A Spirit Ally. Puluu rejected the initial reputation and offered Stinger Venom after the fixture set a saved Neutral standing with the Kurenai. The faction-exclusive Blacksting routes used actual turn-ins after ten Marshfang Rippers or the original Sporewing kill, and each received its claw from the same real Blacksting entry. The earlier Warp Rifts and Eyes of Grillok rewards were seeded as saved progress. Client traversal, group loot, and the later summoning objectives remain open.

Earlier probe attempts exposed a check on a corpse before respawn and hit the synthetic character's health limit during densely repeated kills. The final probe uses the original placements, an explicit live target and player check, and a larger fixture health pool. Both original and repaired runs collected 42 shards on each attempt and recorded exactly 40 objective credits. The repaired data cleared the full stack on abandonment and on reward. The earlier Outland original-data and repaired probes also passed after extracting their shared Tavern Crawl fixture loader.

## Deployment and diagnostics

The canonical worldserver applied `2027_01_01_05_void_ridge_zangarmarsh_quest_items.sql`, reached readiness, and accepted graceful shutdown with exit zero. The live readback confirmed all ten drop records, the 40-shard objective, the original one-to-three-shard loot rows, and the `RELEASED` updater receipt with SHA-1 `D5A71A1BE9FABDE4232CE106ED3ACA69E948687C`.

The final native tests and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The isolated MariaDB shut down with exit zero after removing 69 synthetic reward receipts. No synthetic character, quest log, inventory, or reputation rows remained. The active crash directory was empty and the historical mixed database log retained its hash. The ignored archive `build-extractors/bin/Release/fixed/2027-01-01-void-ridge-zangarmarsh-quest-items/` contains 101 hash-verified diagnostic files. The diagnostics manifest SHA-256 is `94D3F48935F0A93C742EC138FB98206A206BDB1EE2CF7C795D586A4B53EA8893`.

Cleanup removed the new and retained test executables, objects, and maps and the superseded November 29 pre-Azsharite Rat and pre-Hacking Construct rollback executables. Eight files accounted for 220,421,445 bytes. The deletion manifest SHA-256 is `07447F78CE81C3AD787B9C2088EA4CE5D129E88CAB5515F0763C5700EAE77CCD`. The canonical executables, link map, configuration, final link inputs, and recent Twilight rollback copies were preserved.
