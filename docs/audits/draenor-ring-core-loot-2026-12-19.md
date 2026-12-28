# Draenor ring cores and Apexis turn-ins

The current server data supplied Core of Flame (35990) from Gug’rokk and Core of Life (35992) from Yalnu. Both quests reached Khadgar’s reward through native corpse loot. Draenor’s Secret Power (36158) also reached reward on both factions. The loot rates and production code stayed at the deployed values reviewed in the earlier [ring prerequisite audit](draenor-ring-core-routes-2026-12-19.md).

| Quest | Native source | Runtime result |
| --- | --- | --- |
| Core of Flame | Gug’rokk 74790, item 113682, 13.3054% quest roll | Heroic pet kill and rewards for two eligible group members, Mythic player kill and reward, no item on Normal, no Gug’rokk spawn on the tested Keystone route |
| Core of Life | Yalnu 83846, item 114138, 14.2451% quest roll | Heroic pet kill and rewards for two eligible group members, Mythic player kill and reward, no item on Normal or Keystone |
| Draenor’s Secret Power | Zangarra Khadgar 83823, currency 823 | Human and Orc accepted via the two native predecessors. At 4,985 crystals the reward was rejected. The 4,986th crystal completed the objective. Turn-in consumed the exact quantity and unlocked Eyes of the Archmage with Tackling Teron’gor rewarded. |

Both core checks used real instance spawn IDs, ordinary corpse rolls at the deployed rates, the loot packet handlers and native quest rewards. Eligible rolls were retried in separate instances. The final sampled Heroic successes took 26 Gug’rokk corpses and one Yalnu corpse for two recipients. Each Mythic success took two corpses. Pet ownership, unrelated group members, empty objectives after death, full bags, repeated loot packets, exact item consumption and post-reward loot exclusion were exercised. Crystal balance was supplied through the native currency API. Individual Apexis farming sources and a full dungeon run in the client remain separate.

The first fixture run did not load the four boss spawns because its temporary `creature` table shadowed the base table. A second run reproduced a fixture-only access violation in the encounter lookup and eight aborted database connections because it had skipped the native encounter catalog. The corrected fixture loaded the original spawn set and the encounter catalog. Both final runs passed, including a grouped run at the deployed 74-yard group range, with exit 0, clean stderr, no new or changed crash reports and no appended server errors, warnings, assertions or DB errors. The isolated database shut down with exit 0 and zero synthetic character rows. The only database warnings were the eight timestamped connections terminated by the earlier fixture crash.

The checked runtime data matched the canonical readback. The canonical worldserver SHA-256 stayed `BB1DA498C08E945B13EDEDD35EA25FCC2FA642F2F4E52EF1FDC239D284688B52`, the same executable that passed the preceding [canonical startup](nagrand-dragons-tale-2026-12-19.md). The active crash directory was empty and the existing mixed DB error log retained its original bytes.

The archive at `build-extractors/bin/Release/fixed/2026-12-18-ring-core-loot` contains 72 verified files. Manifest SHA-256 is `16147BE27D47E387E9B453B3D1791DF593F02202C0F16FA65DBE4E3F43271533`. The deletion manifest SHA-256 is `9674C3CD1E9E3DD4792B9C75A23EA203384CA0830276A987ACA4D4DAE31AC608`. Four regenerable test files reclaimed 203,618,694 bytes. The regression source stays available in `tools/tests/NativeDraenorRingCoreLoot.cpp`.

The later earned-currency probe completed five original `Assault on the Pit` dailies per faction, then paid Khadgar from the resulting balance. Both characters had 14 crystals left and could start `Eyes of the Archmage`. [Earned Apexis audit](draenor-secret-power-earned-apexis-2026-12-28.md)
