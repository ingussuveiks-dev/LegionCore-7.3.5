# Hellfire Peninsula, Zangarmarsh, and Terokkar Forest quest item abandonment

Nine open level 1–100 collection quests had empty drop slots. The native abandon handler uses these slots to remove quest-only items. Migration 02 records each original item and amount when the quest objective matches and all source drop slots are empty.

| Quest | Item and count | Loot sources exercised |
|---|---|---|
| 9349 Ravager Egg Roundup | 23217 ×12 | Ravager 16933 and egg 181385 |
| 9708 Familiar Fungi | 24238 ×15 | 18117 |
| 9709 Stealing Back the Mushrooms | 24240 ×10 | 18121 and box 182050 |
| 9769 There's No Explanation for Fashion | 24372 ×8 | 18132 |
| 9790 Diaphanous Wings | 24372 ×8 | 18133 |
| 10022 The Elusive Ironjaw | 25837 ×1 | 18670 |
| 10023 Patriarch Ironjaw | 25837 ×1 | 18670 |
| 10484 Cursed Talismans | 30157 ×12 | 16871 |
| 10485 Warlord of the Bleeding Hollow | 30158 ×1 | 16964 |

## Native verification

The original-data counterfactual reproduced a retained item on abandonment for all nine. `NativeOutlandEarlyQuestLoot.cpp` used the ordinary quest accept, abandon, reward, spell, and loot handlers on map 530. The repaired test ran both migrations twice. It checked the original faction gates, player and pet final blows, eligibility on acceptance, native corpse looting, partial abandonment, a full new collection, and the original reward consumption. In two cases a fresh attempt collected the full amount by opening and looting the original placed objects. The faction-exclusive wings and Ironjaw quests each use their respective shared item ID.

In Hellfire Peninsula, the probe accepted *Ill Omens* from its original starter, turned in one talisman, and then completed the 12-talisman and Warlord quests. *Return to Honor Hold* became available. In Zangarmarsh, it collected ten items from the placed Discarded Nutriment sources to start *Familiar Fungi*, and it performed Haalrun's ten actual Mire Hydra kills before *Diaphanous Wings*. In Terokkar Forest, the two real worg rewards unlocked their respective Ironjaw quests. The Horde branch opened *Welcoming the Wolf Spirit* and supplied the original incense. Earlier rewards for 10482 and 9701 were seeded as saved progress. Actual gameplay client traversal, group loot, and the later follow-up objectives remain open. The tenth case restores the blocked Helboar ingredient and verifies the native transition to *Smooth as Butter*. [Helboar audit](helboar-meat-quest-source-2027-01-01.md)

An initial launcher invocation failed to find a migration path. The corrected launcher checks all required paths. The subsequent original-data test exposed missing fixture inputs for two Hellfire phase quests, Tavern Crawl event 86, and spell script bindings already deployed in the live world. The final fixture loads the matching phase and event data and applies the released binding migrations in private shadows. Both final test modes completed cleanly. The isolated MariaDB instance shut down gracefully after removing exactly 33 synthetic reward receipts. No synthetic character, quest log, or inventory rows remained.

## Deployment and diagnostics

The canonical worldserver applied migrations 02 and 03, reached readiness, and accepted graceful shutdown with exit zero. The live readback confirmed all nine cleanup entries and the `RELEASED` receipt for migration 02 with SHA-1 `2339CC2927CC4927DA337ED72F93CDEF07E7912E`. The deployed executable and link map retained their hashes.

The final tests and startup recorded no new or changed crash reports, appended database errors, or unexplained server diagnostics. The active crash directory was empty and the historical mixed database log remained intact. The ignored archive `build-extractors/bin/Release/fixed/2027-01-01-early-outland-quest-items/` contains 38 hash-verified diagnostic files. The diagnostics manifest SHA-256 is `9F0C2BB4D317FAD7BBFC30DE34AB63E8A5213D3ABBD3617A7D2A1E0F704A239E`.

Cleanup removed the new probe executable, object, and map and the two superseded November 28 pre-Huldar and pre-Miran rollback executables. Five files accounted for 154,076,857 bytes. The deletion manifest SHA-256 is `F8173D8C446D56995D94A7CAA063A664D3F01A20AD60342153C65B7B0799008D`. Recent Twilight rollback copies, final link inputs, and diagnostic evidence were retained.
