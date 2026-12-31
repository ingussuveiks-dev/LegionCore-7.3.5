# Outland Nagrand quest item abandonment

Ten Nagrand quests in the level 1–100 backlog had quest-only corpse loot and empty quest drop slots. The native abandon handler uses these slots to remove collected loot from bags. The migration registers the original item and cleanup quantity when the objective, provided item and empty slots match.

| Quest | Item and required count | Loot creature entries exercised | Giver and receiver entry |
|---|---|---|---|
| 9815 Muck Diving | 24469 ×5 | 17154 | 18073 |
| 9821 Eating Damnation | 24473 ×10 | 18062 | 18099 |
| 9851 Clefthoof Mastery | 24496 ×1 | 18259 | 18180 |
| 9852 The Ultimate Bloodsport | 24505 ×1 | 18290 | 18180 |
| 9856 Windroc Mastery | 24513 ×1 | 18257 | 18200 |
| 9859 Talbuk Mastery | 24523 ×1 | 18258 | 18218 |
| 9863 Vile Idolatry | 24542 ×10 | 18207 and 18203 | 18066 |
| 9867 Murkblood Leaders... | 24543 ×1 | 18204 | 18068 |
| 9946 Cho'war the Pillager | 25590 ×1 | 18423 | 18414 |
| 10109 I Must Have Them! | 27807 ×3 | 17158 and 17159 | 19035 |

Eating Damnation keeps its original provided item 24475 alongside the new cleanup entry for collected item 24473. Native acceptance supplies 24475 again on a fresh attempt. The loot tables, quest objectives, faction masks and NPC relations remain in place.

## Verification

`NativeOutlandNagrandQuestLoot.cpp` used disposable characters, private world table shadows and the native quest, combat and corpse-loot handlers on map 530. The original-data run reproduced item retention after abandonment for all ten quests. The repaired run applied the migration twice and passed twelve routes. It checked ordinary and pet final blows, partial stacks, repeat acceptance, rewards and the independent corpse-loot and provided-item cleanup for Eating Damnation. The same player took Shattering the Veil and received its native item 24501. I Must Have Them! opened and accepted Bring Me The Egg! through its original giver.

The test loaded all three original hunting members of group `-9851`. After seeding the earlier prerequisites, it completed each 12-kill second hunt, collected each mastery trophy, and confirmed that The Ultimate Bloodsport could only be accepted after all three actual mastery rewards. It also completed the actual kill prerequisites for Eating Damnation and Cho'war. Abandoning and rewarding Murkblood Leaders preserved the concurrently collected idol until Vile Idolatry itself was abandoned.

The first fixture run tried to attach loot conditions before loading their loot templates and lacked an eligible saved Mag'har standing. The final probe loaded loot before its conditions, checked that Garradar rejected the unfriendly test character, then supplied neutral standing for the eligible route. The corrected original and repaired runs completed without new diagnostics. The isolated MariaDB instance closed cleanly after removal of all 24 synthetic reward receipts. No synthetic character, active quest or faction-standing rows remained. Gameplay client acceptance, UI counters, group loot and physical turn-in are open for client verification.

## Deployment and diagnostics

The canonical worldserver applied migration 30, reached readiness and accepted graceful shutdown with exit zero. The live readback confirmed all ten drop records, the original Gordawg item and the three hunt group members, and the `RELEASED` updater receipt with SHA-1 `865426603F8649E023FB7471162A9CA6655E23CC`. The deployed executable and link map retained their hashes.

The final probes and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The active crash directory was empty and the mixed historical database log remained intact. The ignored archive `build-extractors/bin/Release/fixed/2026-12-31-outland-nagrand-quest-items/` preserves 31 verified diagnostic files. The diagnostic manifest SHA-256 is `BD46FAFEA583AD517F1DAD2D9882517BDA73BD2DEDF27411B38385A7930BC099`.

Cleanup retired the native probe executable, object and map and the superseded November 27 Violet Hold side-wall staging executable and map. Five files accounted for 232,667,206 bytes. The deletion manifest SHA-256 is `E7AFAE4398EEA4816842293A98C23FB9D987CBEE0F6D377C6160EEAFA8CC02B4`. Historical diagnostics, recent Twilight rollback copies and deployed final-link inputs were retained.
