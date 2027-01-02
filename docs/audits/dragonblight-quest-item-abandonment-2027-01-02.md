# Dragonblight quest item abandonment

The original data left all ten quest materials in the player's bags after the normal abandon packet. The quests had the required item objectives and quest-only corpse loot, with empty native item-drop slots. Migration 02 registers each matching item and quantity so the existing quest cleanup removes it on abandonment.

| Quest | Item and count | Loot creature entries exercised |
|---|---|---|
| 11958 Let Nothing Go To Waste | 35686 ×6 | 26197, 26198 |
| 12016 The Bait | 35831 ×1 | 26521 |
| 12045 Shaved Ice | 36728 ×4 | 26316 |
| 12046 Soft Packaging | 36729 ×12 | 26483, 26467 |
| 12048 Scourge Armaments | 36736 ×8 | 26606, 26319 |
| 12056 Marked for Death: High Cultist Zangus | 36741 ×1 | 26655 |
| 12148 One of a Kind | 36854 ×1 | 27006 |
| 12167 Kill the Cultists | 36957 ×5 | 26319 |
| 12188 The Forsaken Blight and You: How Not to Die | 37121 ×10 | 27225, 27229 |
| 12230 Stealing from the Siegesmiths | 37248 ×6 | 27410 |

The native probe accepted the quests at the original map 571 placements, killed the actual enemies, looted their corpses, and used normal abandon, re-acceptance, and reward packets. Horde used direct player killing blows and Alliance used a player-owned pet. Both versions of Disturbing Implications admitted One of a Kind. Collecting all twelve Soft Packaging materials completed the quest, and abandoning it cleared all twelve. The other cases verified cleanup after partial collection and successful turn-in after retry. The migration applied twice before the repaired run.

The checks covered immediate follow-up acceptance and both saved Venomspite prerequisites. The prerequisite rewards that precede this batch were represented by saved state in the fixture. The World data supplied the matching creature placements, quest objectives, and quest-only loot chances. Client traversal and group loot remain outside this check.

The canonical database returned all ten item and quantity pairs with the original objectives. Its updater records migration 02 as `RELEASED` with SHA-1 `87B7EF3CB8F1318103DEE32DDFB21D3720FA50A3`. The repaired data uses the existing Release executable with SHA-256 `47D91C666104D040247E1990E1E05F941EC815EBDAD86E6F79B95304ABC6CF03`.

The native original-data and repaired cases exited 0 with empty stderr. The private MariaDB shut down gracefully after removing 38 synthetic reward receipts. No test character, active quest log, or inventory rows remained. Canonical worldserver reached readiness and shut down with exit 0. No new or changed crash reports, appended database errors, or unexplained server diagnostics appeared. The historical mixed database log retained its hash.

The verified diagnostics are in `build-extractors/bin/Release/fixed/2027-01-02-dragonblight-quest-items/`. The diagnostic manifest SHA-256 is `0214E8B336B12D58A168D5B8BD94F8F7DA1E45744FD409F05680D2A6B2D91B93`. Cleanup removed the new probe executable, object and map and the audited October rollback executable from the Garrison gossip follow-up. The four files totaled 131,797,220 bytes. The deletion manifest SHA-256 is `2CAA3892C04C5697758E03D0C09784751F2DA6708771CF5451D7585DF9626C7E`.
