# Dragonblight and Zul’Drak quest item abandonment

The original data left these ten collection materials in the player's bags after the normal abandon packet. The item objectives and quest-only corpse loot already existed. Migration 03 registers the matching items and quantities in the empty native item-drop slots so quest abandonment removes them. The migration leaves quest objectives, faction and prerequisite data, creature records, and loot chances intact.

| Quest | Item and count | Loot creature used in the regression |
|---|---|---|
| 12254 Without a Prayer | 37350 ×1 | 27246 Bishop Street |
| 12269 Not In Our Mine | 37411 ×10 | 27401 Risen Wintergarde Miner |
| 12285 Do Unto Others | 37565 ×1 | 27210 High General Abbendis |
| 12458 Seeds of the Lashers | 37882 ×3 | 27254 Emerald Lasher |
| 12464 My Old Enemy | 37565 ×1 | 27210 High General Abbendis |
| 12553 Skimmer Spinnerets | 38514 ×5 | 28258 Hath'ar Skimmer |
| 12554 Malas the Corrupter | 38521 ×1 | 28255 Malas the Corrupter |
| 12609 Stocking the Shelves | 38610 ×7 | 28221 Trapdoor Crawler |
| 12610 Clipping Their Wings | 38620 ×7 | 28233 Zul'Drak Bat |
| 12639 The Frozen Earth | 38681 ×7 | 28411 Frozen Earth |

The native probe accepts at the original map 571 placements, uses native damage and corpse-loot packets, abandons, reaccepts, and turns in. The original-data run asserts the retained-item bug. The repaired run applies the migration twice and asserts both cleanup and successful turn-in after retry. Alliance uses one-hit finishing blows from an owned pet. Horde uses direct player kills. Bishop Street is attackable by Horde and High General Abbendis is attackable by both factions in the tested quest state. Both Abbendis versions grant and consume the same original item at their own faction-specific questgivers. The Frozen Earth additionally covers abandonment after collecting all seven essences.

The probe checks both immediate follow-up items and all three prerequisites of A Tangled Skein. At Captain Arnath, Siphoning the Spirits (12799) must be rewarded before either collection can be accepted. The probe completes and turns in 12799 through native drops and verifies that abandoning either collection keeps the other collection and its item. Earlier prerequisite rewards were seeded in the fixture. The first probe run had the direction of the 12799 prerequisite reversed in its assertion. That assertion was corrected against live and fixture quest add-on records before the successful original-data and repaired runs. Abandonment of 12799 itself remains a separate collection candidate. Group loot, combat AI rotations, and client traversal remain outside this check.

Canonical worldserver applied migration 03 and reached readiness, then shut down gracefully with exit 0. Readback matched all ten pairs and the updater recorded `RELEASED` with SHA-1 `D228E3426445202D06ACE02D4AA208DF1621638D`. The repaired data uses the existing Release executable with SHA-256 `47D91C666104D040247E1990E1E05F941EC815EBDAD86E6F79B95304ABC6CF03`.

The confirmed original-data and repaired probes exited 0 with empty stderr. The private MariaDB shut down gracefully after removing exactly 56 synthetic reward receipts. No synthetic character, active quest, or inventory rows remained. The native probes, fixture shutdown, and canonical startup showed no changed crash reports, appended database errors, or unexplained server diagnostics. The existing mixed database log retained its hash.

The verified diagnostics are in `build-extractors/bin/Release/fixed/2027-01-02-dragonblight-zuldrak-quest-items/`. The diagnostic manifest SHA-256 is `FBC6C1BB34A9F085616ABB3A16CD88EFC0141C792212C307E86C549534B0AB43`. Cleanup removed the completed probe executable, object and map as well as the superseded October pre-currency-loot executable. The four files totaled 130,459,686 bytes. The deletion manifest SHA-256 is `B4530DA793B31FA88811D64A20D73AC5AFF826DC13FAB5357C0C02DFB71C9CBD`. The recent rollback copies and the runtime binaries, configuration, and diagnostics were preserved.
