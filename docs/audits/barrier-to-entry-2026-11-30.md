# Barrier to Entry

Quest 25999 uses kit 56263 to arm eight mines in Talondeep Pass. Saurboz 34341 provides the kit and handles the original reward. The isolated baseline reproduced a visitor opening the shared button without the quest or the kit. Once opened, the button could also stay occupied indefinitely because its auto-close time was zero.

The repair uses the fourteen original placements of disarmed mine 203413, the active quest attempt and the same carried kit throughout the native 77976 cast. The effect publishes armed trap 203414 at the selected mine, changes the disarmed mine's button state and then awards credit through the native player and eligible-group handler. The migration sets the button's auto-close time to 60 seconds, matching the native armed spell duration. The trap retains its original spell 77979.

`Test-QuestObjectLootNative.ps1 -BarrierToEntry` covers Saurboz's normal acceptance, a visitor's denied click, eight distinct real mine and trap pairs, repeat attempts against the same armed mine after item cooldown, the native button reset, kit removal and a real selection from the reward package. The probe advances the button's reset deadline directly so it can observe the core reset. Client placement cues, trap detonation presentation and concurrent group play remain client checks.

Related Windshear cage and Stonetalon item admission regressions passed. The isolated wrapper checked exit status, stdout/stderr, crash files, DBErrors and appended server diagnostics. The original counterfactual and fixture iterations are preserved with the final results.

The canonical worldserver started, applied migration 22 and shut down cleanly. Its SHA-256 is `F65F6E378A856B3874ECF5C5FCC4A8F518B0E9F72F4E4E36E80176CD68678391`. The final link map identifies the rebuilt Spell, SpellEffects and GameObject objects. MariaDB readback confirmed the migration is RELEASED, all fourteen original placements remain, and the 60-second auto-close value occupies Data2. The hash-verified evidence and cleanup manifest are under `build-extractors/bin/Release/fixed/2026-11-30-barrier-to-entry/`.
