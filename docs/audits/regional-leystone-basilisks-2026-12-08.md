# Regional Leystone Basilisks

The six world quests had no rotation and used the early forty-spike objective. The 26972 objective catalog and TDB 735.00 specify sixty Leystone-Encrusted Spikes 134104. The repair adds the twelve-hour rotations and uses the existing Leystone Basilisk 103514, native corpse loot and mining loot. It preserves all nine original Stormheim placements.

| Quest | Collection area | World state | Additional spawns |
|---|---|---|---|
| 41498 | Legion Camp Ruin 7351 | 11147 | 12 |
| 41502 | Thas'talah Basin 7668 | 11150 | 12 |
| 41503 | Ash'theran 7746 | 11151 | 12 |
| 41504 | Garden of the Moon 7667 and Crescent Vale 7913 | 11152 | 12 |
| 41506 | Hafr Fjall 8393 | 11154 | 8 |
| 41507 | Helmouth Shallows 7847, with native area group 4471 also admitting 8428 | 11155 | 12 |

The 22908 quest polygons and 26972 collision identify the collection areas. Exact-entry public Basilisk markers are available for five of the six routes. Thas'talah Basin placements use the original quest polygon and paths connected to existing local spawns. Ash'theran has one exact-entry marker, with additional connected samples inside the original quest polygon. All sixty-eight additions have verified ground routes. The original 7.3.5 placement rows were unavailable. [Leystone Basilisk map](https://www.wowhead.com/npc%3D103514/leystone-basilisk)

The isolated regression reproduced all six missing rotations and applied the migration twice through SQL shadows. Both factions completed native corpse looting and Mining 32606 at skill 75 with player, pet and guardian killing blows. The tests covered the first tap, area and unlock admission, moving between Garden of the Moon and Crescent Vale, sixty spikes, item consumption, one reward and phase removal. Hafr Fjall also exercised the preserved existing sources. The mining probe used an adjacent valid ground position to check line of sight on sloping terrain. The two Highmountain Basilisk quests and Leyworms passed their retained checks. Eighteen verified synthetic reward rows were removed and the source fixture remained unchanged.

Quest 41505 has its own Stormheim polygon where the native area is the parent zone. That variant remains open for a position-bound admission check. Quest 41501 is level 110 with minimum level 110 in the working world data and falls outside the 90–100 audit.

The working update receipt is `E0F20B550FE3ACFA90BE6E20C87E3C37843D60FF`. The data-only change retained the canonical executable SHA-256 `943A73426C3EB972DBEE30880346D7D5D9010043EE7A9C714B8FC46A7D432863` with both game servers stopped. Diagnostics found no new crashes, warnings, errors or assertions. Canonical `Crashes` remained empty and the 6256-byte mixed `DBErrors.log` was preserved. The archive under `build-extractors/bin/Release/fixed/2026-12-08-regional-leystone-basilisks/` contains 311 files with manifest SHA-256 `B920E5A4D2087DC30B1F9A0FE3E7358C193C0D97D43AAF1F27CC7757315E56BE` and a cleanup record for 151880917 bytes. The geometry probe remains in use for 41505. Client traversal and the next canonical startup remain pending.
