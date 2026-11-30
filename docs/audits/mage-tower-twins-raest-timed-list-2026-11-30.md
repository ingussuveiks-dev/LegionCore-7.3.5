# Raest's shadow waves in Thwarting the Twins

During the Affliction challenge on map 1684, the player reached a quest state ready for turn-in and reported that Karam stayed in place. The live database log recorded four rejected SmartScript actions for Raest (116409) between 14:36:13 and 14:37:58, 35 seconds apart.

The live database binds Raest to `npc_mage_tower_raest`. Its `RaestAI` derives from `SmartAI` and owns an initialized SmartScript. Creature event 17 starts timed list 116409 on `SELF`. The list sends activation data to the five shadow orbs 119580 through 119584. The previous dispatch required the template's `AIName` to be `SmartAI`, which rejected the list even though the runtime delegate implements it.

For a creature's `SELF` action, timed list dispatch now accepts the enabled `SmartAI` delegate that owns the current SmartScript. It uses the existing invoker and timer handling. Cross-actor and game-object dispatch retain their existing checks. The event, five orb actions, challenge criteria and spell data need no migration.

The Release build compiled `SmartScript.cpp`. The staged worldserver links `ProcessAction` from `game:SmartScript.obj` and `SetScript9` from `game:SmartAI.obj`. Its SHA-256 is `37FA6062F17966476A13399CE306BD73E9CD7E57B1C981D1D37E9C27A955B85B`. The build was staged while the live server was in use. No separate automated or startup test was run during the live session. The active database log retains the four entries and the older entry for creature 0, which remains unresolved. The crash directory was empty at inspection.

The live data supplies Karam's initial attack action and two Purgatory windows. The cause of Karam staying in place remains unresolved. The client retest needs to exercise Karam's pursuit, the orb waves and newly appended diagnostics.

After the user stopped worldserver, the staged executable and link map were promoted to the canonical Release directory at 14:51 Europe/Riga. Their installed hashes matched the staged files. The previous executable and map are retained in the local rollback directory. The pre-retest snapshot recorded a 710-byte `DBErrors.log`, a 55,144,323-byte `Server.log` and an empty crash directory. The user will launch the server for the next client check.
