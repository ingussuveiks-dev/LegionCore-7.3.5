# Shadowmoon Valley quest item abandonment

Ten open level 1–100 quests had quest-only creature or object loot and empty native drop slots. Migration 06 registers the original item and amount for each matching objective. Acquisition rates, objective counts, faction masks, reputation requirements, and follow-up links retain their original data.

| Quest | Item and count | Loot sources exercised |
|---|---|---|
| 10568 Tablets of Baa'ri, Aldor | 30596 ×12 | 21455 and objects 184869, 184870 |
| 10571 Oronu the Elder, Aldor | 30649 ×1 | 21663 |
| 10589 Gaining Access, Alliance | 30695 ×1 | 19755 |
| 10604 Gaining Access, Horde | 30695 ×1 | 19755 |
| 10660 What Strange Creatures... | 30819 ×8 | 21408 |
| 10661 Spleendid! | 30819 ×8 | 21408 |
| 10673 Felspine the Greater | 30851 ×1 | 21897 |
| 10678 The Main Course! | 30851 ×1 | 21897 |
| 10683 Tablets of Baa'ri, Scryers | 30596 ×12 | 21455 and objects 184869, 184870 |
| 10684 Oronu the Elder, Scryers | 30649 ×1 | 21663 |

## Native verification

`NativeShadowmoonQuestLoot.cpp` exercised acceptance, actual corpse and world-object loot, abandonment, retry, and reward on map 530. The original-data counterfactual retained loot after abandonment in all ten quests. The repaired data cleared the loot in all ten after applying the migration twice. The routes used ordinary player and pet killing blows.

Both Tablets of Baa'ri quests required Friendly with the appropriate Shattrath affiliation. The test switched the saved reputation while a tablet quest and its collected tablet were present, checked rejection of the competing affiliation's offer, and verified the same exclusive-group gate after the original reward. Each fresh attempt collected all 12 tablets from two placed object models through the original 6477 opening spell. Their native rewards opened the matching Oronu quests and then both Ashtongue Corruptors offers.

Both Deathforge routes required their respective Warbringer rewards and delivered the unlocked Invasion Point quest to its own receiver. The earlier Warbringer receipts were seeded as saved progress. The Alliance character took the native gizzard from an eligible corpse, completed The Second Course, and opened The Main Course. In the private fixture, the probe verified the original 1.8704% gizzard chance before selecting the successful roll. The Horde character took Frankly, It Makes No Sense after the native spleen reward and checked that the Felspine offer remained locked while the intermediate quest was active. Its earlier completion was then seeded. The Arcano-Scorp control sequence, portal traversal, group loot, and live client checks remain open. The retained early Outland tests passed in both data modes with the shared object-opening helper.

## Deployment and diagnostics

The canonical worldserver applied `2027_01_01_06_shadowmoon_quest_item_abandonment.sql`, reached readiness, and accepted graceful shutdown with exit zero. The live readback confirmed the ten drop records, both reputation routes and their original requirements, and the `RELEASED` updater receipt with SHA-1 `456FC92D0907F99A671F431321EC99E768DEBEB0`.

The final native tests and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The isolated MariaDB shut down with exit zero after removing 65 synthetic reward receipts. No synthetic character, quest log, inventory, or reputation rows remained. The active crash directory was empty and the historical mixed database log retained its hash. The ignored archive `build-extractors/bin/Release/fixed/2027-01-01-shadowmoon-quest-items/` contains 38 hash-verified diagnostic files. The diagnostics manifest SHA-256 is `6EB87083D66A8FA671636F944535BC8581836B0FFC364A6B58F50E6E3F849A18`.

Cleanup removed the new and retained test executables, objects, and maps and the superseded November 29 pre-Orgrimmar Gatekeeper and pre-Wings of Steel rollback executables. Eight files accounted for 220,369,703 bytes. The deletion manifest SHA-256 is `62B6116A5D387B7B17839507C7F0B222BF09300074D043E0758C7CDFED7A7366`. The canonical executables, link map, configuration, final link inputs, and recent Twilight rollback copies were preserved.
