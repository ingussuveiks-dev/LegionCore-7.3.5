# Val’sharah Leystone Deposits

The three quests had no rotation or deposits in the working world data. All three pointed to a creature credit, while the 26972 objective catalog and TDB 735.00 specify ten quest ores. The existing ore loot rows were already correct. The repair reconnects the original deposit templates to those rows and preserves the 75 Mining and 41694 prerequisites.

| Quest | Deposit and ore | Verified approach | World state |
|---|---|---|---|
| 41439 Exquisite Leystone Deposits | 247912 and 141233 | 7666 Shadowfen | 11112 |
| 41440 Magnificent Leystone Deposits | 247913 and 141234 | 7642 Bradensbrook | 11113 |
| 41441 Superior Leystone Deposits | 247914 and 141236 | 7780 Black Rook Hold | 11114 |

TDB 735.00 uses AreaGroupID 0 for all three quests. That restores area-based rotation admission for Exquisite and Magnificent, which previously had a Moonrest group and a zone-wide group. The chosen sites follow the exact-entry object map data and the 26972 terrain. All thirty locations have a connected route from a verified ground approach. Nearby samples in the same cluster provide enough accessible deposits where the public marker is outside the collection area or shares a location with another marker. The original 7.3.5 spawn rows were unavailable. The personal-loot template values 69021–69023 follow the adjacent object family and their server behavior was verified. [Exquisite](https://www.wowhead.com/object%3D247912/exquisite-leystone-deposit) · [Magnificent](https://www.wowhead.com/object%3D247913/magnificent-leystone-deposit) · [Superior](https://www.wowhead.com/object%3D247914/superior-leystone-deposit)

The native fixture reproduced the original missing schedule and sources, then ran the migration twice in isolated temporary tables. Alliance and Horde miners each completed ten casts of ordinary Mining 195122 and looted the matching ore through normal packets. The test covered Mining below 75, missing unlock, nearby incorrect areas, personal loot from the same placements, a single reward, quest ore consumption and phase removal. The four Azsuna deposit checks also passed. Fourteen synthetic reward rows were removed after verifying their provenance. The source fixture remained unchanged.

The working update receipt is `65A2EE885CBF33311EF33C6AD2BC0EAFAA383FFA`. The data-only change retained the canonical executable SHA-256 `943A73426C3EB972DBEE30880346D7D5D9010043EE7A9C714B8FC46A7D432863` with both game servers stopped. Diagnostics found no new crashes, warnings, errors or assertions. Canonical `Crashes` remained empty and the existing 6256-byte mixed `DBErrors.log` was preserved. The archive under `build-extractors/bin/Release/fixed/2026-12-08-valsharah-leystone-deposits/` contains 114 files with manifest SHA-256 `5E7CD6CF5F685192F1605F3A0867621661C3D9BEC3ACA96AD5E3F7790EEE532A` and a cleanup record for 342345620 bytes. The next canonical startup and client traversal and visuals remain pending.
