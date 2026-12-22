# Pick Your Part (10206)

Papa Wheeler offers the quest after 10265. The original objective 257124 requires ten pieces of Ethereal Technology 28457. The Heap contains eleven placements of model 183813 and seventeen of model 183814. Both use the native 1690 lock, whose collection skill is handled by spell 3365, and both reference loot table 20035. The local TDB 735.00 world archive confirms these two model links and one guaranteed quest-only item per successful collection.

The working loot table used 99.5249%. An additional loot row at entry 183814 had no object template link because that numbered object also uses 20035. The migration restores the guaranteed drop, removes the unused duplicate and sets the native abandonment quantity to ten. The server admits a character who still needs this quest item at both original shared models.

## Server verification

The expected failing baseline used the real opening spell and showed that a character without the quest could activate a shared source. A quest holder could collect an item and keep it after abandoning the quest. The fixture measured the original chance and then used a deterministic loot roll in the baseline to reproduce the abandonment result.

The repaired fixture applied the SQL twice. It checked the prerequisite, denied an ineligible opening and let the eligible character collect from that same placement. It exercised both original object models, repeat loot requests, partial abandonment, reacceptance, storage of all ten items, opening denial after completion and the native reward. The reward consumed the ten items and enabled 10333.

The native and Release linker maps identify the tested `GameObject.obj` in `QuestLootChest::IsUnavailable`. The canonical `worldserver.exe` SHA-256 is `C517ED39DC8C338810A55321A3D293C41B57B730562B9CDA7560EFF648903872`. The updater applied both Wheeler migrations, reached readiness and shut down with exit code 0. The first readback reported a failed assertion without the per-query results. Two readbacks with detailed output each passed all six checks for migration hashes, cleanup, loot, placements and quest links. The native and canonical checks produced no new crash reports or unexplained server diagnostics.

The refreshed catalog covered 23,748 quests and changed the findings of only 10206 and 10234. Cleanup candidates fell from 2,854 to 2,852 and unlinked object loot tables from 276 to 275. The shared static visibility review remains visible in the catalog.

The local archive `build-extractors/bin/Release/fixed/2026-12-22-netherstorm-wheeler-collection/` contains 139 diagnostic files from the native tests, server startup, readbacks and catalog. The diagnostic manifest SHA-256 is `F3F83B3F8E6A30F5AD7866FE51ABE1A76A8FCE05FF1F1D3D30142FAF163BCDD3`. Nine superseded build files totaling 492,366,773 bytes were removed. The deletion manifest SHA-256 is `0A3D2A48DBF81485533875C49F2118ED977C01CCAF15A77BB81B9EC4EE6ED8F9`. All 214 protected files matched their recorded hashes after cleanup, including the current linker inputs and two newest rollback builds.

## Client verification

Client checks remain open for the collection animation, highlight, both models and two characters using the same spawn.
