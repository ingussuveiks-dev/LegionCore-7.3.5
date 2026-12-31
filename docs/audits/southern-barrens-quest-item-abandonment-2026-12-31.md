# Southern Barrens quest item abandonment

The level 1–100 backlog includes collection quests whose original quest-only corpse loot remains in the player's bags after abandonment. These ten Southern Barrens cases had item objectives and matching Legion 7.3.5 loot rows, with all four quest drop slots empty. The native abandon packet uses the quest drop slots to remove these items. The migration fills the first slot and its quantity only when the matching objective and the original empty slots are present.

| Quest | Item and count | Loot creature entries | Original giver → receiver |
|---|---|---|---|
| 24513 Eye for an Eye | 49771 ×2 | 37157 | 37136 → 37136 |
| 24514 Raptor Scraps | 49772 ×8 | 37083, 37084 | 37138 → 37138 |
| 24551 Meet the New Boss | 49850 ×10 | 37585 | 3433 → 37679 |
| 24571 Lashvine Seeds | 49876 ×4 | 37093 | 38314 → 38314 |
| 24574 To Harvest Chaos | 49883 ×1 | 37092 | 37570 → 37570 |
| 24620 Hearts-is-Hearts | 49946 ×1 | 37556 | 37908 → 37908 |
| 24621 Smarts-is-Smarts | 49947 ×1 | 37926 | 37908 → 37908 |
| 24634 Intelligence Warfare | 50054 ×1 | 37924, 38033 | 37837 → 37837 |
| 24956 Silencing Rageroar | 52036 ×1 | 38663 | 38804 → 38804 |
| 25000 Teegan's People | 49772 ×8 | 37083, 37084 | 38621 → 38873 |

Raptor Scraps and Teegan's People have disjoint race masks and use the same eight hides. Native faction change clears active quests. The migration changes only the ten quest template rows. The loot tables, objective quantities, creature placements and quest relations still drive acquisition and turn-in.

## Verification

`NativeSouthernBarrensQuestLoot.cpp` uses private world table shadows, actual creatures, the native corpse loot and quest packet handlers, and disposable characters. The original-data run reproduced retained items in all ten cases. The repaired run applied the SQL twice and passed twelve routes, including human and orc runs for the two neutral quests. It checked partial stacks and Captain Peake's two-item drop, abandonment, reacceptance, both hide sources, both Intelligence Warfare sources and the required hand-ins. Pet final blows exercised owner loot and kill credit, including the five Outgrowths for 24574 and four lieutenants for 24956. Each required kill awarded one count after the native player event queue ran.

The probe checked that 24565, 24619 and 24944 gate their successors, then seeded the earlier rewarded receipts. It exercised the actual 24620 reward before accepting and finishing 24621 on the same player. It checked that the real 24574 and 24634 turn-ins unlock 24601 and 24637 respectively. The first fixture run stopped on the 24574 assertion because the test had skipped the player event queue after the direct kill. The corrected original and repaired runs process that queue and completed with exit zero. The test database was closed gracefully after removing its 16 synthetic reward receipts.

The canonical worldserver applied `2026_12_31_23_southern_barrens_quest_items.sql`, reached readiness, and accepted graceful shutdown with exit zero. A read-only live query confirmed all ten item and quantity pairs and the `RELEASED` updater receipt with text-mode SHA-1 `B2244E6CC5719748703D3EC468A69BC9B6C48B14`. The deployed executable and link map retained their previous hashes. The final probes and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The existing mixed historical database log remained intact. Gameplay client acceptance, UI counters, group loot and physical turn-in are open for client verification.

## Local diagnostic archive and build cleanup

The ignored runtime archive `build-extractors/bin/Release/fixed/2026-12-31-southern-barrens-quest-items/` contains 33 verified diagnostic files. Its diagnostic manifest SHA-256 is `4221A59EC5DB0BA509D920D6D6FEB544F857BB3E982C5CC082C822D4711F37D5`. The initial fixture assertion remains in the archive with its corrected rerun. The active crash directory was empty.

Cleanup removed the new probe's executable, object and map and the superseded November 30 Aluneth Rift and Bilaal stage executables and maps. Seven files accounted for 401,838,432 bytes. The deletion manifest SHA-256 is `16B47325368476D719E80B9931A701835B2D211CEA5D564B00D37F449A827D64`. Both recent Twilight rollback copies and the deployed final-link inputs were retained.
