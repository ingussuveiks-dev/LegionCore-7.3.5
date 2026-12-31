# Blade’s Edge Mountains and Terokkar Forest quest item abandonment

Ten level 1–100 quests had quest-only corpse loot and empty quest drop slots. The native abandon handler uses these slots to remove collected loot from bags. The migration registers the original item and required count for each quest when its objective matches and the provided item and drop slots are empty.

| Quest | Item and count | Loot creature entries exercised | Giver and receiver entry |
|---|---|---|---|
| 10016 Timber Worg Tails | 25807 ×12 | 18476, 18477 | 18387 |
| 10018 Vestments of the Wolf Spirit | 25812 ×12 | 18476, 18477 | 18384 |
| 10456 Marauding Wolves | 30184 ×4 | 20748 | 21066 |
| 10487 Dust from the Drakes | 30174 ×4 | 20713 | 21117 |
| 10617 Silkwing Cocoons | 30791 ×8 | 20747 | 21895 |
| 10618 The Softest Wings | 30792 ×12 | 21839 | 21896 |
| 10632 Cutting Your Teeth | 30798 ×5 | 20751 | 21118 |
| 10671 More than a Pound of Flesh | 30840 ×5 | 20668 | 21824 |
| 10717 Poaching from Poachers | 31119 ×5 | 21809 | 21983 |
| 10851 The Totems of My Enemy | 31651 ×5 | 20765, 20766 | 22312 |

The probe uses a Silkwing Larva placement visible in the ordinary phase. The live data has 27 phase-1 and five phase-2 placements for entry 20747. Loot sources, drop chances, placement phases, objective thresholds, and quest relations keep their original data.

## Verification

`NativeBladesEdgeTerokkarQuestLoot.cpp` exercised the native quest, combat, and corpse-loot handlers with six disposable characters and isolated world table shadows on map 530. The original-data counterfactual reproduced retained loot on abandonment for all ten quests. The repaired test applied the migration twice and passed all ten, including partial loot, abandonment, fresh acceptance, full collection, and native reward consumption. The probe covered direct player and pet final blows. Abandoning and then rewarding The Softest Wings preserved the cocoon collected for the concurrently active Silkwing Cocoons quest.

The probe verified faction gating and actual turn-ins for both Terokkar worg routes, then accepted and abandoned The Elusive Ironjaw and Patriarch Ironjaw through their original NPCs. Both versions of The Encroaching Wilderness and Ridgespine Menace required their original 12, 12, and 10 kill credits and a reward before the next collection opened. The two Protecting Our Own offers, Whelps of the Wyrmcult, and Spirit Calling accepted after the preceding reward, supplied their original items, and cleaned those items on abandonment. Earlier rewards for 10584, 10682, and 10846 were seeded as saved progress. Client visibility, group loot, UI counters, and traversal of the follow-up objectives remain open.

The first fixture run omitted the loot tables for the three real prerequisite kill targets, causing missing-loot diagnostics. The final fixture loads all three records. The repeated counterfactual and repaired runs completed without new diagnostics. The private MariaDB shut down gracefully after removing all 32 synthetic reward receipts. No synthetic character, active quest, or inventory rows remained.

## Deployment and diagnostics

The canonical worldserver applied `2027_01_01_01_blades_edge_terokkar_quest_items.sql`, reached readiness, and accepted graceful shutdown with exit zero. The live readback confirmed all ten drop records, the original predecessor and follow-up fields, and the `RELEASED` updater receipt with SHA-1 `77E9FCB6F0F283D7BCBD9E187D1911162A0CC97A`. The worldserver executable and link map retained their hashes.

The final tests and startup recorded no new or changed crash reports, appended database errors, or unexplained server diagnostics. The active crash directory was empty and the historical mixed database log remained intact. The ignored archive `build-extractors/bin/Release/fixed/2027-01-01-blades-edge-terokkar-quest-items/` contains 31 hash-verified diagnostic files. The diagnostics manifest SHA-256 is `B0B22BCDFBEA9FA129D1BFFAD5E1F207EBA11117DB27D500F504823BD1E0A1BF`.

Cleanup removed the native test executable, object, and map, plus the superseded November 28 pre-Runaway Shredder rollback executable. The four files accounted for 109,597,125 bytes. The deletion manifest SHA-256 is `F268DE329B83E45D0226744366467EB9A3C035DAB1E9175CE30F791E8814AF59`. The recent Twilight rollback copies, final link inputs, and diagnostic evidence were retained.
