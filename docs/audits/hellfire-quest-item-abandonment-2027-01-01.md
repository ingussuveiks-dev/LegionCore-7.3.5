# Hellfire Peninsula quest item abandonment

Ten open level 1–100 quests had empty drop slots. The native abandon handler uses these slots to remove quest-only loot from bags. The migration records the original objective item and count when the objective and empty drop slots match.

| Quest | Item and count | Loot creature entries exercised |
|---|---|---|
| 9351 Voidwalkers Gone Wild | 23218 ×10 | 16974 and 16975 |
| 9356 Smooth as Butter | 23239 ×12 | 16972 |
| 9366 In Need of Felblood | 23269 ×6 | 16951 |
| 9372 Demonic Contamination | 23336 ×6 | 16880 |
| 9381 Trueflight Arrows | 23387 ×8 | 16973 |
| 9387 Source of the Corruption | 29113 ×5 | 17058 |
| 9396 Magic of the Arakkoa | 23483 ×4 | 16966 and 16967 |
| 9420 The Finest Down | 23588 ×8 | 17034 and 17035 |
| 9424 Makuru's Vengeance | 23589 ×10 | 16846 and 16847 |
| 9490 The Rock Flayer Matriarch | 23687 ×1 | 17057 |

## Native verification

`NativeHellfireQuestLoot.cpp` exercised the native accept, abandon, corpse-loot, and reward handlers at the actual map 530 placements. The original-data counterfactual reproduced retained loot for all ten quests. The repaired test applied migration 04 twice and passed eleven routes, including Alliance and Horde versions of the Demonic Contamination lead-in. It exercised direct and pet final blows, fresh acceptance and collection after abandonment, completion and reward consumption. The probe also finished the Horde counterpart 9466, using the placed Wanted Poster and the shared Blacktalon claw.

Both Cenarion introductory quests (10442 and 10443) used their native givers and rewards. After collecting and abandoning the blood-sample quest, the Alliance character kept the tainted meat and purification mixture for active quest 9361. The probe also preserved those items through the blood-sample reward, took the original Cenarion antidote, and checked abandonment of that follow-up. It completed actual Helboar purification before repeating the Smooth as Butter collection. The Felblood reward opened The Cleansing Must Be Stopped and supplied its original Signaling Gem.

The probe gathered all 30 pieces at three models of placed Zeppelin Debris and confirmed that Screed offered Voidwalkers Gone Wild after the reward. Mirren's branch consumed the original vendor item and required Friendly with Honor Hold before his trust quest could complete. The test supplied the purchased item and Friendly standing as fixture inputs. Makuru waited for the actual Return to Obadei turn-in. The earlier Ravager Egg Roundup and In Search of Sedai rewards were seeded as saved progress. The previous ten Outland cases passed their original-data and repaired native regressions again after extracting the shared test helpers. Client traversal, group loot, and the later altar and antidote objectives remain open.

## Deployment and diagnostics

The canonical worldserver applied `2027_01_01_04_hellfire_quest_item_abandonment.sql`, reached readiness, and accepted graceful shutdown with exit zero. The live readback confirmed the ten drop records, the original quest transitions and provided items, and the `RELEASED` updater receipt with SHA-1 `5EFEFD2F6515116A7685C92068EF81B41A02637B`.

The two Hellfire checks, two retained Outland checks, and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The isolated MariaDB shut down with exit zero after removal of all 73 synthetic reward receipts. No synthetic characters, quest log rows, or inventory rows remained. The active crash directory was empty and the historical mixed database log retained its hash.

The ignored archive `build-extractors/bin/Release/fixed/2027-01-01-hellfire-quest-items/` contains 38 hash-verified diagnostic files. The diagnostics manifest SHA-256 is `9A045444AFEDA6689C569B8F555A99B793F20DF6AD5AE7291E7997CD2C4CDC81`. Cleanup removed the two test executables, objects, and maps and the superseded November 29 pre-Stone Cold and pre-Club Foote rollback executables. Eight files accounted for 221,273,399 bytes. The deletion manifest SHA-256 is `D9FD2BBF24B6CF2FB2572081A9E69B59429F67A20F8EA15D35657F8369943AF2`. The canonical executable, link map, configuration, and recent Twilight rollback copies were verified after cleanup.
