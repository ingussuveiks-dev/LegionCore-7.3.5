# Regional Leystone Seams

The three quests had no rotation or mining objects in the working world data. The released objective requires six pieces of the corresponding ore for each quest. The migration restores native Mining 195122 access and the matching 26972 world states. It connects the three templates to their existing quest loot rows and preserves their models, lock and native area groups.

| Quest | Seam and ore | Verified approach | World state |
|---|---|---|---|
| 41495 Brilliant Leystone Seams | 247987 and 141228 | 7361 Ley-Ruins of Zarkhenar | 11144 |
| 41496 Raw Leystone Seams | 247988 and 141218 | 7910 Sleeper's Barrow | 11145 |
| 41497 Wild Leystone Seams | 247989 and 141241 | 8095 Nastrondir | 11146 |

Brilliant retains the native Zarkhenar Temple and Ley-Ruins area group. Wild retains the Nastrondir, Nashal's Watch and Stormtorn Foothills area group. The chosen sites follow the exact-entry public map data, matching 26972 terrain and connected ground approaches. The Raw sites are on the connected cave floor beneath the surface marker and gated by the Sleeper's Barrow area. The Brilliant personal loot value 69012 follows the adjacent templates. The original 7.3.5 spawn rows were unavailable. [Brilliant](https://www.wowhead.com/quest%3D41495/brilliant-leystone-seams) · [Raw](https://thewowdb.com/quest/raw-leystone-seams-41496/) · [Wild](https://warcraft.wiki.gg/wiki/Wild_Leystone_Seam)

The native fixture reproduced the absent rotations and sources, then ran the migration twice through SQL shadows. Both factions completed six Mining casts and native loot packets per quest. The tests covered missing unlocks, skill below 75, wrong-area rejection including the surface above Raw, personal loot from the same placements, ore consumption, a single reward and phase removal. All five regional Leystone outcrop checks passed again. Sixteen verified synthetic reward rows were removed and the source fixture remained unchanged.

The working update receipt is `2D0FBACF903714E324071EAD355DD8CA80619EE2`. The data-only change retained the canonical executable SHA-256 `943A73426C3EB972DBEE30880346D7D5D9010043EE7A9C714B8FC46A7D432863` with both game servers stopped. Diagnostics found no new crashes, warnings, errors or assertions. Canonical `Crashes` remained empty and the 6256-byte mixed `DBErrors.log` was preserved. The archive under `build-extractors/bin/Release/fixed/2026-12-08-regional-leystone-seams/` contains 116 files with manifest SHA-256 `A622E61AFCB6196E73EA2CBA23C454ABF7DB25FD5759CB7E8DDA3E349D5D947A` and a cleanup record for 342396376 bytes. The next canonical startup and client traversal and visuals remain pending.
