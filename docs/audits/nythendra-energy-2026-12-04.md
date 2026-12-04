# Nythendra energy cycle, 2026-12-04

## Raid Finder observation

In Emerald Nightmare (map 1520, instance 18), Nythendra (entry 102672) repeatedly stood up and collapsed during an active pull. The server recorded her dropping her tank target at 13:45:49. The subsequent 13:46:32–13:49:19 trace recorded 27 in-map health samples for each of the three bots assigned to tank, all at 100%. The raid brought Nythendra from 91.2% to 47.9% health during that recording. The baseline logger did not capture individual melee swing packets. It recorded no periodic energize ticks from spell 203552.

## Cause and repair

`Creature::GetPowerIndex` accepts energy for a creature whose primary power type is energy. The boss reset tried to write 100 energy without selecting that type. The check then read zero. It could also run again while the boss was still passive and clear the pending phase-end event.

Reset now selects energy, sets its maximum to 100 and fills it. The zero-energy transition clears the ordinary events and schedules the existing 20-second phase end. The next energy check is armed after the phase end restores the aggressive state and ordinary abilities. The Legion 7.3.5 spell data has a self-targeted periodic energize effect on Heart of the Swarm (203552), with 5 energy per 1-second tick.

## Deployment and verification

- Compiled the changed production object and confirmed the Release linker used it for the boss registration and reset. The same link included the existing Raid Finder instance, LegionBot and Empress Gambit code. The deployed `worldserver.exe` SHA-256 is `A9F8604A40DD7C02124B39A6A2E34DEE1C0AAAD9E7A926B02A8CAC598C4240D4`.
- The pre-fix client run added no crash report or `DBErrors.log` bytes. The rotation trace and the unresolved Mistweaver spell-0 errors were retained locally. A baseline for the client retest is recorded in the ignored `.codex/raid-rotation-2026-12-04/` directory.
- Following the user-led gameplay workflow, the release was deployed while both servers were stopped. Separate autonomous gameplay and regression tests were skipped. A live pull still needs to confirm initial melee and breaths, energy recovery during Heart of the Swarm, and melee resuming after the first and later cycles.
