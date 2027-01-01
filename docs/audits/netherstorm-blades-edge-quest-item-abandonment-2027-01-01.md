# Netherstorm and Blade’s Edge Mountains quest item abandonment

Seven Netherstorm and three Blade’s Edge Mountains quests had empty native drop slots. Migration 07 registers each original quest-only item and amount when the objective and empty slots match. The existing faction gates, quest links, and reward requirements remain in place.

| Quest | Item and count | Loot sources exercised |
|---|---|---|
| 10199 That Little Extra Kick | 28417 ×5 | 18879, 18880 |
| 10262 A Heap of Ethereals | 29209 ×10 | 18875, 19642 |
| 10300 Rebuilding the Staff | 29216 ×4 | 18872, 18873 |
| 10312 The Annals of Kirin'Var | 29331 ×1 | 19543 |
| 10342 Securing the Shaleskin Shale | 29464 ×5 | 20210 |
| 10433 Keeping Up Appearances | 29801 ×10 | 20671 |
| 10437 Recipe for Destruction | 29822 ×8 | 18870, 18869 |
| 10510 Into the Draenethyst Mine | 30315 ×5 | 21238 and placed object 184689 |
| 10715 Into the Churning Gulch, Horde | 31132 ×7 | 21381, 21380 |
| 10799 Into the Churning Gulch, Alliance | 31132 ×7 | 21381, 21380 |

## Native verification

`NativeNetherstormBladesEdgeQuestLoot.cpp` exercised acceptance, actual corpse and world-object loot, abandonment, retry, and reward on map 530. The original-data counterfactual retained loot after abandonment in all ten quests. The repaired data cleared the loot in all ten after applying both migrations twice. The routes used ordinary player and pet killing blows.

The probe completed Shaleskin Shale before the Nether Ray stingers. It obtained Pentatharon's actual crystal before A Heap of Ethereals and exercised the existing Friendly Consortium repeatable turn-in with a fresh batch of insignias. The two next offers after Rebuilding the Staff and Recipe for Destruction still issued their original items. The actual Keeping Up Appearances reward opened The Dynamic Duo and Audi accepted delivery. The Draenethyst test opened an original mine crystal through spell 6477, verified cleanup of its item, and completed a later attempt with corpse loot. Both faction-specific introductions used their respective starters and handed off at Baron Sablemane. The Alliance variant also issued its original Goodnight, Gronn item.

Earlier receipts for Assisting the Consortium, The Archmage's Staff, Curse of the Violet Tower, On Spirit's Wings, and Favor of the Gronn were seeded as saved progress. The probe checked the original admission gates and actual rewards from the covered entry points. Client traversal, group loot, and the later flight and summoning objectives remain separate. The first fixture lacked two unrelated quest definitions referenced by the loaded loot conditions and selected the wrong opening spell for the mine crystal. The final fixture loads both quest definitions and uses the crystal's original opening lock route. Dathric's book drop has its own migration and test. [Annals audit](kirin-var-annals-drop-2027-01-01.md)

## Deployment and diagnostics

The canonical worldserver applied migrations 07 and 08, reached readiness, and accepted graceful shutdown with exit zero. The live readback confirmed the ten drop records, both Gulch handoffs, the Consortium repeatable requirements, and the `RELEASED` updater receipt for migration 07 with SHA-1 `54D5989C665D8C060876B21D8FDCAD7DF8459342`.

The final native tests and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The isolated MariaDB shut down with exit zero after removing 42 synthetic reward receipts. No synthetic character, quest log, inventory, or reputation rows remained. The active crash directory was empty and the historical mixed database log retained its hash. The ignored archive `build-extractors/bin/Release/fixed/2027-01-01-netherstorm-blades-edge-quest-items/` contains 38 hash-verified diagnostic files. The diagnostics manifest SHA-256 is `8AD4B58DBD4FC481C4B932E030BE14A3824296BF61D0A4B74D81F78684822370`.

Cleanup removed the new test executable, object, and map and the superseded November 29 pre-Hand-me-downs and pre-Paratrooper rollback executables. Five files accounted for 153,210,794 bytes. The deletion manifest SHA-256 is `23FD1D36D7BF6518BF20E2BE02A3157D4DB29D78F875F1445EE117E613DAFCB3`. The canonical executables, link map, configuration, final link inputs, and recent Twilight rollback copies were preserved.
