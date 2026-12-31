# Desolace and Stonetalon quest item abandonment

Seven Desolace quests and three Stonetalon Mountains quests had quest-only corpse loot and empty quest drop slots. The native abandon handler uses those slots to remove the items from bags. The migration registers the original item and cleanup quantity when the objective and empty slots match.

| Quest | Item and required count | Loot creature entries exercised | Giver and receiver entry |
|---|---|---|---|
| 14251 New Beginnings | 49026 ×15 | 4696 | 35757 |
| 14252 Good Gold For Bad Tail | 49030 ×15 | 4728 | 35757 |
| 14253 Fletch Me Some Plumage! | 49032 ×25 | 4692 | 35757 |
| 14325 Will Work For Food | 49170 ×5 | 35409 | 36163 |
| 14339 Delivery Device | 49195 ×3 | 4701 | 4498 |
| 14378 Hunting Brendol | 49221 ×1 | 36353 | 36329 |
| 14379 Rock Lobstrock! | 49222 ×7 | 11562 and 11563 | 36378 |
| 25741 Preparations for the Future | 55280 ×10 | 4005 and 4006 | 40898 |
| 26060 Da Voodoo: Stormer Heart | 56796 ×1 | 4008 | 3995 |
| 26061 Da Voodoo: Ram Horns | 56797 ×6 | 34894 | 3995 |

Fletch Me Some Plumage has the native remove-extra-items flag. Its one-to-six-item bundles can leave up to 30 feathers in bags when the objective reaches 25. Registering item 49032 with zero cleanup quantity selects native surplus removal for abandonment and reward. The other nine quests use their original objective amounts. The patch preserves the loot rows, objective counts, quest flags, race masks and reward links.

## Verification

`NativeDesolaceStonetalonQuestLoot.cpp` used disposable characters and private world table shadows with the native quest, combat and corpse-loot handlers. The original-data run reproduced item retention on abandonment for all ten quests and feather retention above 25 on reward. The repaired run applied the migration twice and passed 13 routes. It checked ordinary and pet final blows, partial stacks, repeat acceptance, both Lobstrock and Preparations sources, and the original feather counter with up to 30 items in bags. Accepting Bizby's tail collection alongside the other two quests confirmed its stack survived both their abandonment and their rewards.

The test checked the preceding admission gates before seeding the earlier 14318, 14338 and 26059 rewards. It completed the genuine Delivery Device → Maurin's Concoction and Hunting Brendol → An Impactful Discovery handoffs, including the two deliveries to Karnum and their faction-specific successor eligibility. The original questgiver and faction gates kept the Horde-only 14346 offer out of the Alliance Rock Lobstrock reward flow. Actual Stormer Heart and Ram Horns rewards unlocked the next Da Voodoo quests. The isolated MariaDB instance closed cleanly after removal of all 18 synthetic reward receipts. Gameplay client acceptance, UI counters, group loot and physical turn-in are open for client verification.

## Deployment and diagnostics

The canonical worldserver applied migration 28, reached readiness and accepted graceful shutdown with exit zero. The live readback confirmed all ten drop records, the original feather bundle and the `RELEASED` updater receipt with SHA-1 `A2AE30F1C6BD386A6C20ADD7E3B7C2FB0E9AD59F`. The deployed executable and link map retained their hashes.

The final probes and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The active crash directory was empty and the mixed historical database log remained intact. The ignored archive `build-extractors/bin/Release/fixed/2026-12-31-desolace-stonetalon-quest-items/` preserves 24 verified diagnostic files. The diagnostic manifest SHA-256 is `3B2934EA24CAA51EC17B6B672DB5E55836BA8511012A07C9C96713243854D782`.

Cleanup retired the native probe executable, object and map and the superseded December 15 Tanaan rally staging executable and map. Five files accounted for 241,533,443 bytes. The deletion manifest SHA-256 is `174A7EAD37DE777424387B149EA2094B18E950F9574F24C69F52313A30C99EFB`. The Tanaan rollback pair, historical diagnostics, recent Twilight rollback copies and deployed final-link inputs were retained.
