# Winterspring quest item abandonment

Ten active Winterspring quests in the level 1–100 backlog had quest-only loot and empty quest drop slots. The native abandon handler uses those slots to remove the items from bags. The migration registers the original item and cleanup quantity when the objective and empty slots match.

| Quest | Item and required count | Sources exercised | Giver and receiver entry |
|---|---|---|---|
| 28518 Legacy of the High Elves | 64441 ×1 | Creature 48740 | 48659 |
| 28530 Scalding Signs | 64449 ×7 | Creatures 48767 and 48768 | 9298 |
| 28537 In Pursuit of Shades | 64463 ×1 | Creature 48678 | 10920 |
| 28540 Doin' De E'ko Magic | 64465 ×1 | Creature 48765 | 10307 |
| 28610 Rubble Trouble | 64586 ×6 | Creature 48960 | 48965 |
| 28625 Chop Chop | 64587 ×10 | Creature 48952 | 48965 |
| 28631 The Perfect Horns | 64664 ×1 | Creature 49235 | 10305 |
| 28701 Out of Harm's Way | 64675 ×5 | Placed chests 207301 | 11079 |
| 28837 Altered Beasts | 66052 ×5 | Creature 49161 | 10929 |
| 28840 Winterwater | 65903 ×7 | Ice Avatar 50250 and Frostilicus 50251 | 10929 |

Frostilicus can drop two Winterwater units at once. Four bundles yield eight carried items while the quest counter shows seven. The migration registers a zero cleanup quantity for this single-use item so the native abandonment and reward paths remove the surplus as well. The original bundle sizes, chances, objective count and quest links remain in place. The older Winterspring quests that share objectives with legacy variants were outside this batch.

## Verification

`NativeWinterspringQuestLoot.cpp` used disposable characters, private world table shadows and the native quest, kill, open-lock and loot handlers. The original-data run reproduced item retention after abandonment for all ten quests and a surplus after the Winterwater reward. The final repaired run applied the migration twice and passed twelve routes. It checked ordinary and pet final blows, partial stacks, repeated acceptance, both Winterwater sources and bags containing eight units at abandonment and reward.

For Out of Harm's Way the test used separate native chest placements before and after abandonment, checked the inactive player's quest activation state and replayed the loot packet to verify that each chest supplied the item once. The first test used an opening spell incompatible with the native lock. The corrected test used spell 6478 for lock 43 and completed without new diagnostics.

The test obtained the original delivery items after Rubble Trouble and Chop Chop, then handed them to their actual separate receivers. It also collected the tablet and three ritual objects, rewarded The Owlbeasts' Defense and Magic Prehistoric, and verified the native auto-acceptance of Winterwater for both an orc and a human. The isolated MariaDB instance closed cleanly after removal of all 24 synthetic reward receipts. Gameplay client acceptance, UI counters, group loot and physical turn-in are open for client verification.

## Deployment and diagnostics

The canonical worldserver applied migration 27, reached readiness and accepted graceful shutdown with exit zero. The live readback confirmed all ten drop records, the original chest and both Winterwater loot sources, and the `RELEASED` updater receipt with SHA-1 `A5655881E09641859E7A43C9D29C021DCC35AB6D`. The deployed executable and link map retained their hashes.

The final probes and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The active crash directory was empty and the mixed historical database log remained intact. The ignored archive `build-extractors/bin/Release/fixed/2026-12-31-winterspring-quest-items/` preserves 31 verified diagnostic files. The diagnostic manifest SHA-256 is `E132D1E6D5EC2EC0A5465D8EC56FC6974B7D6063999D9015A78314AEDB4FA3E4`.

Cleanup retired the native probe executable, object and map and the superseded November 27 Dreadlord opening-stage executable and map. Five files accounted for 232,721,172 bytes. The deletion manifest SHA-256 is `FD4AD89BC0FE19EAC13A2EDA7F7A58EB5463F1572EE7A763BE07DDC841A5468D`. The recent Twilight rollback copies, deployed final-link inputs and historical diagnostic evidence were retained.
