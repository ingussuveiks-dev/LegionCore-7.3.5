# Azsuna Leystone Deposits

The working world data had four mining quests that referenced a creature credit and had neither a rotation nor mining deposits. The 26972 client objectives and TrinityCore's 7.3.5 historical data agree that each quest requires ten pieces of its own ore. The repair uses the native 75 Mining and 41694 prerequisites and twelve-hour world quest rotations.

| Quest | Deposit and ore | Collection area | World state |
|---|---|---|---|
| 41434 Glowing Leystone Deposits | 247908 and 141223 | 7348 Oceanus Cove | 11108 |
| 41435 Smooth Leystone Deposits | 247909 and 141224 | 7352 El'dranil Shallows | 11109 |
| 41437 Fine Leystone Deposits | 247910 and 141225 | 7341 Nor'Danil Wellspring and 7360 Llothien Highlands | 11110 |
| 41438 Charged Leystone Deposits | 247911 and 141238 | 7344 Shipwreck Arena | 11111 |

The released objective rows are 282373, 282374, 282377 and 282378. The existing Smooth ore loot row remains and the corrected deposit links to it through mining lock 38. The missing Fine deposit template uses the same model, lock and personal loot behavior as its neighbors. The migration uses unused native phase IDs 6347, 6348, 6349 and 6351. Each phase requires the current rotation and an accepted quest.

The coordinates were reconstructed from exact-entry two-dimensional map pins and the extracted 26972 map. The lower Oceanus Cove samples connect through the cave floor. The Fine samples connect through the Wellspring and Highlands. Charged samples follow connected ground and shallows around Shipwreck Arena. Smooth's ten locations sit on the seabed, above the Academy, with a collision-free route from the water surface. The original 7.3.5 spawn rows were unavailable. [Glowing](https://www.wowhead.com/object%3D247908/glowing-leystone-deposit) · [Smooth](https://www.wowhead.com/object%3D247909/smooth-leystone-deposit) · [Fine](https://www.wowhead.com/object%3D247910/fine-leystone-deposit) · [Charged](https://www.wowhead.com/object%3D247911/charged-leystone-deposit)

The native harness reproduced the four missing rotations using the original fixture, then applied the migration twice in isolated temporary tables. It exercised the level-110 Alliance and Horde paths, the unlock and skill gates, nearby wrong areas, rotation admission, collision, ordinary Mining 195122 and native autostore loot packets. Both players used the same deposit placements. Each route yielded ten ore and a single reward, consumed the task ore and cleared its phase. The Smooth test set the player's swimming state and verified an open water column at each deposit. Existing Highmountain outcrops and Massive deposits passed their retained checks.

The first geometry probe used a search radius shorter than the height API's upward offset and reported a false floor failure. The corrected probe checked all forty placements and the final native regression retained the floor and water assertions. The private fixture had fourteen synthetic reward receipts, which were removed after ownership and source-table checks. No test created a crash or added unexplained errors, warnings or assertions. Canonical `Crashes` remained empty and the existing 6256-byte mixed `DBErrors.log` was preserved.

The deployed world update receipt is `3AEF61C6BA8641A7A49E4AFB998F86A0B9B04227`. The data-only repair retained the canonical executable SHA-256 `943A73426C3EB972DBEE30880346D7D5D9010043EE7A9C714B8FC46A7D432863`. Both game servers remained stopped. The diagnostic archive under `build-extractors/bin/Release/fixed/2026-12-08-azsuna-leystone-deposits/` contains 195 files with manifest SHA-256 `6B517B768CDC5BBB4E980A53928EE8E7BEA31B99D23E31D2E0C147F3493737B8` and a cleanup record for 342405392 bytes of test binaries and build outputs. Client visuals, traversal and the next canonical startup remain pending.
