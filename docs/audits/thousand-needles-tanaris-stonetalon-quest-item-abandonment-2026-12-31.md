# Thousand Needles, Tanaris and Stonetalon quest item abandonment

Five Thousand Needles quests, three Tanaris quests and two Stonetalon Mountains quests had quest-only corpse loot and empty quest drop slots. The native abandon handler uses those slots to remove the items from bags. The migration registers the original item and cleanup quantity when the objective and empty slots match.

| Quest | Item and required count | Loot creature entries exercised | Giver → receiver |
|---|---|---|---|
| 24957 Get The Centipaarty Started | 52041 ×20 | 5455, 5458 | 38849 → 38849 |
| 25521 I'm With Scorpid | 54856 ×6 | 40656, 40717 | 40580 → 40580 |
| 25522 Gargantapid | 54855 ×1 | 40581 | 40580 → 40580 |
| 25873 Horn of the Traitor | 56139 ×1 | 41458 | 45271 → 41392 |
| 25874 Horn of the Traitor | 56139 ×1 | 41458 | 45271 → 41446 |
| 25934 World First: Gnomegen | 56224 ×1 | 34911 | 41664 → 41664 |
| 25935 Hungry Pups | 56223 ×6 | 34898 | 41638 → 41638 |
| 28045 The Greatest Flavor in the World! | 62911 ×8 | 47388, 48177 | 47383 → 47383 |
| 28087 Death to all Trappers! | 62924 ×8 | 47479 | 47471 → 47471 |
| 28125 Something to Wear | 63035 ×10 | 47583, 47585 | 47580 → 47580 |

Get The Centipaarty Started uses one- and two-item bundles and has the native remove-extra-items flag. Registering item 52041 with zero cleanup quantity selects native surplus removal for abandonment and reward, including a real twenty-first item. The other nine quests use their original counts. Both Horn of the Traitor variants use the same physical horn and have disjoint race masks. The loot tables, quest objectives, faction masks and NPC relations remain in place.

## Verification

`NativeThousandNeedlesAndNearbyQuestLoot.cpp` used disposable characters, private world table shadows and the native quest, combat and corpse-loot handlers. The original-data run reproduced item retention on abandonment for all ten quests and the extra item remaining after the Centipaarty reward. The repaired run applied the migration twice and passed eleven routes. It checked ordinary and pet final blows, partial stacks, repeat acceptance, twenty-one actual carried items at abandonment and reward, and the original counter cap of twenty.

Montarr rejected the other faction's horn offer for each test character. Each wrong receiver rejected the actual horn reward packet and kept the completed quest and horn in the player's bags. The correct receiver then accepted the hand-in. Both actual Special Delivery for Brivelthwerp variants supplied and consumed their keg, unlocked the flavor quest and let the character finish it. The tests also accepted the real follow-ups to Centipaarty, Death to all Trappers and Something to Wear, including the native provided items where applicable.

The retained Desolace and Stonetalon probe passed all 13 routes after the shared surplus-loot test function was extracted. Its test recorded up to 30 feathers from Dread Swoops. The isolated MariaDB instance closed cleanly after removal of all 31 synthetic reward receipts from both probes. Gameplay client acceptance, UI counters, group loot and physical turn-in are open for client verification.

## Deployment and diagnostics

The canonical worldserver applied migration 29, reached readiness and accepted graceful shutdown with exit zero. The live readback confirmed all ten drop records, the original centipaar and horn loot sources and the `RELEASED` updater receipt with SHA-1 `7CCAF0B105560BDE5D294DFD1DA573461894B243`. The deployed executable and link map retained their hashes.

The final probes and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The active crash directory was empty and the mixed historical database log remained intact. The ignored archive `build-extractors/bin/Release/fixed/2026-12-31-thousand-needles-nearby-quest-items/` preserves 31 verified diagnostic files. The diagnostic manifest SHA-256 is `A8911BBB493D1FC9D63AAFB481BB07A1F5AF0A3AC5F7FCBAF633237540B9EB37`.

Cleanup retired the two native probe executables, objects and maps and the superseded November 30 Aluneth Vault exit staging executable and map. Eight files accounted for 300,248,337 bytes. The deletion manifest SHA-256 is `ACA26267450962F198A9384593643BD274B9C94D41B76664F6B154C4F088814C`. The Aluneth Vault exit rollback pair, historical diagnostics, recent Twilight rollback copies and deployed final-link inputs were retained.
