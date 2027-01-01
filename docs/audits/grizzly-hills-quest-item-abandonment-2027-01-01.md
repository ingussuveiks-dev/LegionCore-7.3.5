# Grizzly Hills quest item abandonment

Ten level 1–100 quests had empty native drop slots. Migration 09 records the original quest-only corpse item and quantity when the existing objective and empty slots match. The existing loot chances, objective counts, faction masks, and item sources retain their original data.

| Quest | Item and count | Loot creature entries exercised |
|---|---|---|
| 12175 Gray Worg Hides | 37010 ×3 | 26592 |
| 12176 A Minor Substitution | 37020 ×6 | 27131 |
| 12183 Looking the Part | 37035 ×1 | 27177 |
| 12201 The Overseer's Shadow | 37035 ×1 | 27177 |
| 12207 Vordrassil's Fall | 37199 ×6 | 26366 |
| 12219 The Failed World Tree | 37199 ×6 | 26366 |
| 12222 Secrets of the Flamebinders | 37229 ×3 | 27259 |
| 12229 A Possible Link | 37251 ×8 | 26428 and 26357 |
| 12246 A Possible Link | 37251 ×8 | 26428 and 26357 |
| 12256 The Flamebinders' Secrets | 37229 ×3 | 27259 |

## Native verification

`NativeGrizzlyHillsQuestLoot.cpp` exercised acceptance, native corpse looting, abandonment, retry, and reward at the actual map 571 placements. The loot counterfactual applied only the Voldrune prerequisite migration so the Alliance talisman quest could enter the same ordinary gameplay path. All ten retained their items under the original cleanup data. All ten cleared their items with the cleanup migration applied twice. Both direct player and pet killing blows were exercised.

The probe completed Gray Worg Hides before A Minor Substitution and accepted Jun'ik's Coverup afterward. The two uniform quests issued their respective Alliance and Horde cameras. The Vordrassil routes completed the actual seven Silverbrook Hunters and Vladek or eight Silverbrook Defenders prerequisites. In the Alliance route, A Possible Link stayed locked until both previous rewards were present. In the Horde route, abandoning and then rewarding A Possible Link preserved a slime sample for the concurrently active Vordrassil's Fall quest. The Voldrune routes passed their original turn-ins and fork admission. [Voldrune audit](voldrune-alliance-prerequisites-2027-01-01.md)

Earlier receipts for 12180, 12204, 12220, 12308, 12412, and 12468 were seeded as saved progress. The probe checked the gates that those receipts satisfy. Client traversal, group loot, and use of the issued cameras remain open.

## Deployment and diagnostics

The canonical worldserver applied migrations 09 and 10, reached readiness, and accepted graceful shutdown with exit zero. The live readback confirmed the ten drop records and the `RELEASED` updater receipt for migration 09 with SHA-1 `4E9197FF49977F0EF9D160A7EAC6F665521A3B2B`.

All three native checks and the canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The isolated MariaDB shut down with exit zero after removing 40 synthetic reward receipts. No synthetic character, quest log, inventory, or reputation rows remained. The active crash directory was empty and the historical mixed database log retained its hash. The ignored archive `build-extractors/bin/Release/fixed/2027-01-01-grizzly-hills-quest-items/` contains 31 hash-verified diagnostic files. The diagnostics manifest SHA-256 is `6D54E46155E5C5FBC5F178FB58162BB4E1319DA7AAD939D4D7804AEBD638AA12`.

Cleanup removed the new test executable, object, and map and the superseded November 29 pre-Bloodpetal Seed and pre-Swarmer rollback executables. Five files accounted for 153,247,956 bytes. The deletion manifest SHA-256 is `B507DC2887CDC9C380B90B64331B96ADF365987D0CD8DD736AE32A5809519A3D`. The canonical executables, link map, configuration, final link inputs, and recent Twilight rollback copies were preserved.
