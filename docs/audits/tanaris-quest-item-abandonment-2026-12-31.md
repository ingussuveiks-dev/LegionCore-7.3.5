# Tanaris quest item abandonment

Ten Tanaris quests in the level 1–100 backlog had quest-only corpse loot and empty quest drop slots. The native abandon handler uses those slots to remove quest loot from bags. The migration registers the original item and cleanup quantity when the objective and empty slots match.

| Quest | Item and required count | Loot creature entries exercised | Original giver and receiver |
|---|---|---|---|
| 24931 Gazer Tag | 51793 ×5 | 5420 | 11811 |
| 24933 Chicken of the Desert | 51778 ×6 | 5427 | 38706 |
| 25021 Blood to Thrive | 52064 ×6 | 5645, 5646 | 38927 |
| 25025 Sang'thraze the Deflector | 52069 ×1 | 40648 | 38927 |
| 25026 Darkest Mojo | 52072 ×6 | 38909 | 38927 |
| 25063 Terrapination | 52282 ×1 | 5431 | 39059 |
| 25065 You Too, Brute? | 52281 ×1 | 39061 | 39059 |
| 25068 The Crumbling Past | 52284 ×5 | 38916 | 38922 |
| 25541 Filling Our Pockets | 54829 ×20 | 40632, 40635 | 38703 |
| 26887 Filling Our Pockets | 54829 ×20 | 40635, 40632 | 38704 |

Both Filling Our Pockets quests have the native remove-extra-items flag and use bundles of one to three items. The last bundle can leave 21 or 22 items in bags while the objective shows 20. Both disjoint faction variants register item 54829 with cleanup quantity zero, which selects the native surplus cleanup at abandonment and reward. The other eight use the original objective amount. The objective counts, loot tables, quest flags, race masks and reward links stay in place.

## Verification

`NativeTanarisQuestLoot.cpp` used disposable characters and private world table shadows. The older shadow database first received the two already released prerequisite fixes for Mazoga's retired introduction. The original-data run took and abandoned each quest using the native quest and corpse-loot packets. All ten retained items on abandonment. The two pirate hand-ins also retained their surplus under the original data. The final repaired run applied the new migration twice and passed 13 routes. It checked partial stacks, repeat acceptance, player and pet final blows, both pirate sources and real 21- or 22-item stacks. The objective count capped at 20, and abandonment and reward both removed the surplus.

The test seeded only the earlier 24932, 24949 and 25054 rewards after verifying their admission gates. The same players completed the actual Mazoga 25021 → 25025 → 25026 and turtle 25063 → 25065 handoffs. The Mazoga chain passed for both human and orc characters. The real pirate rewards unlocked 24950 and 25166 for their respective factions. The local MariaDB instance closed cleanly after removal of all 16 synthetic reward receipts. Gameplay client acceptance, UI counters, group loot and physical turn-in are open for client verification.

## Deployment and diagnostics

The canonical worldserver applied migration 26, reached readiness and accepted graceful shutdown with exit zero. The live readback confirmed all ten drop records, both original pirate loot sources and the `RELEASED` updater receipt with SHA-1 `E51EB7DC41C3DC6F20729457207AFC38DF8A44ED`. The deployed executable and link map retained their hashes.

The final probes and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The active crash directory was empty and the mixed historical database log remained intact. The ignored archive `build-extractors/bin/Release/fixed/2026-12-31-tanaris-quest-items/` preserves 31 verified diagnostic files. The diagnostic manifest SHA-256 is `9CD745400D7517280C937C2274F03FB42140C514454DB3C964A265F1E44F5CE0`.

Cleanup retired the native probe executable, object and map and the superseded November 23 Broken Shore raven staging executable and map. Five files accounted for 231,778,849 bytes. The deletion manifest SHA-256 is `6195691F47891A7ECB363153DEC6F4601405AA60C069B888650C5A98674D5A6D`. The distinct Broken Shore rollback, recent Twilight rollback copies and deployed final-link inputs were retained.
