# Stormheim Leystone Deposits

The four quests had no rotation or deposits and referenced a creature credit. The 26972 objective catalog and TDB 735.00 specify ten pieces of the corresponding quest ore. The repair preserves the native 75 Mining gate and the existing area groups. The Dark deposit now uses its existing loot row. The Ancient template and three missing loot rows are restored.

| Quest | Deposit and ore | Collection area | World state |
|---|---|---|---|
| 41442 Striking Leystone Deposits | 247915 and 141235 | 7542 Weeping Bluffs | 11115 |
| 41443 Ancient Leystone Deposits | 247916 and 141243 | 7608 Hrydshal, 7610 Stormwing Rookery and 7611 Galebroken Path | 11116 |
| 41444 Dark Leystone Deposits | 247917 and 141244 | 7603 Blackbeak Overlook | 11117 |
| 41445 Stormy Leystone Deposits | 247918 and 141240 | 7694 Skold-Ashil and 7700 Ranger's Foothold | 11118 |

Stormy's native area group also includes Crowley's Overlook and Vault of Eyir. The new deposits follow the exact-entry public map data around Skold-Ashil and Ranger's Foothold. The 26972 ground and local approaches were verified for all forty deposits, including the three Ancient areas. The original 7.3.5 placement rows were unavailable. The Ancient template uses the neighboring five-field mining and personal-loot profile, including inferred personal loot value 69037. [Striking](https://www.wowhead.com/object%3D247915/striking-leystone-deposit) · [Ancient](https://www.wowhead.com/object%3D247916/ancient-leystone-deposit) · [Dark](https://www.wowhead.com/object%3D247917/dark-leystone-deposit) · [Stormy](https://www.wowhead.com/object%3D247918/stormy-leystone-deposit)

Native PlayerCondition 47897 references quest 45727. Both 45727 and 41694 use QuestV2 completion bit 24589, so either legitimately rewarded unlock satisfies the client condition. The native harness first needed a larger quest index for 45727. A subsequent assertion wrongly expected the earlier quest to be rejected, and the 26972 catalog identified the shared completion bit. The final regression exercises both unlock paths, including rejection with neither unlock and with 74 Mining after unlock.

The original fixture reproduced the absent rotations. The final staged test applied the migration twice through SQL shadows. Both factions completed ordinary Mining 195122 casts and native loot packets across all four routes, with wrong-area rejection, personal loot from the same placements, one reward, item consumption and phase removal. The three Val’sharah deposit regressions passed. Fourteen verified synthetic reward rows were removed and the source fixture was preserved.

The working update receipt is `3030B2F763D08CD35CC8A50B3193EC376C3B7A6C`. The data-only change retained the canonical executable SHA-256 `943A73426C3EB972DBEE30880346D7D5D9010043EE7A9C714B8FC46A7D432863` with both game servers stopped. Diagnostics found no new crashes, warnings, errors or assertions. Canonical `Crashes` remained empty and the 6256-byte mixed `DBErrors.log` was preserved. The archive under `build-extractors/bin/Release/fixed/2026-12-08-stormheim-leystone-deposits/` contains 185 files with manifest SHA-256 `9C5484586D3468339FC47E6A52E51534CFB8500486A2F0C63E47FCA185BD720E` and a cleanup record for 353725054 bytes. The next canonical startup and client traversal and visuals remain pending.
