# Regional Leystone Outcroppings

The five world quests had no rotations or mining objects in the working world data. Four still used a creature credit. The released objective requires one piece of the corresponding ore for each quest. The migration restores native Mining 195122 access and the matching 26972 world states. The Hardened template now references its existing loot row and the other four deposits now have quest ore loot rows.

| Quest | Outcrop and ore | Verified approach | World state |
|---|---|---|---|
| 41454 Luminous Leystone Outcropping | 247937 and 141226 | 7361 Ley-Ruins of Zarkhenar | 11124 |
| 41455 Gleaming Leystone Outcropping | 247938 and 141229 | 7345 Mak'rana seabed | 11125 |
| 41457 Radiant Leystone Outcropping | 247939 and 141230 | 8333 Tangled Cleft | 11126 |
| 41458 Hardened Leystone Outcropping | 247940 and 141227 | 7659 Heroes' Rest underground | 11127 |
| 41459 Dense Leystone Outcropping | 247941 and 141242 | 7563 Cove of Nashal rock | 11128 |

The reconstructed locations use exact-entry map markers, existing quest points and 26972 collision. The Hardened marker overlaps multiple floors. The river-cave account, existing underground Leystone vein and a connected route from the local cave spawn establish the lower floor. The outcrop is a short distance from the ordinary vein. Its personal loot value 69024 follows the adjacent templates. The Gleaming site has a clear swimming route to the surface. The original 7.3.5 spawn rows were unavailable. [Gleaming](https://warcraft.wiki.gg/wiki/Gleaming_Leystone_Outcropping_%28quest%29) · [Hardened](https://www.wowhead.com/quest%3D41458/hardened-leystone-outcropping) · [Dense](https://www.wowhead.com/quest%3D41459/dense-leystone-outcropping)

The original fixture reproduced five missing rotations. The staged regression applied the migration twice in SQL shadows and tested both factions with each native unlock and Mining 75. It covered the missing unlock and skill gates, negative nearby areas, underwater mining, a failed cast from the surface above Hardened, ordinary loot packets, personal loot from the single shared object, one reward, item consumption and phase removal. All four Stormheim deposit regressions passed again. Eighteen verified synthetic reward rows were removed and the source fixture remained unchanged.

The working update receipt is `559461E6AF6C0D25338D51AE13F8B476B611F5C9`. The data-only change retained the canonical executable SHA-256 `943A73426C3EB972DBEE30880346D7D5D9010043EE7A9C714B8FC46A7D432863` with both game servers stopped. Diagnostics found no new crashes, warnings, errors or assertions. Canonical `Crashes` remained empty and the 6256-byte mixed `DBErrors.log` was preserved. The archive under `build-extractors/bin/Release/fixed/2026-12-08-regional-leystone-outcrops/` contains 161 files with manifest SHA-256 `4740E0AE36FEF1CE5784CDE82F1A3293F8EE934F098277202FD5A314C161ED30` and a cleanup record for 151344046 bytes. The geometry probe was retained for the ongoing seam checks. The next canonical startup and client traversal and visuals remain pending.
