# Mistweaver Teachings of the Monastery, 2026-12-04

## Raid Finder observation

The 13:46:32–13:49:19 Emerald Nightmare rotation capture recorded accepted casts for all 24 LegionBots. The Mistweaver accepted 49 core cast starts, including eight Renewing Mist casts. The server independently logged actual Renewing Mist heals. It also issued 15 spell-ID-0 errors for the Mistweaver during the detailed recording. Each error timestamp coincided with Blackout Kick (100784) in the same or immediately preceding second.

The rotation trace also recorded movement rejections against Nythendra for Shadow (276) and Elemental (154). The trace came from the broken boss energy cycle. Movement and throughput should be measured again on the repaired encounter before attributing these rejections to a specific movement rule.

## Cause and repair

Teachings of the Monastery (202090) schedules the additional Blackout Kick and consumes a stack. It also issued a custom mana restoration cast with the default spell ID zero whenever its optional Spirit of the Crane aura (210802) was absent. The mana cast now runs inside the existing aura guard. The delayed kick, stack consumption and mana amount for an eligible monk are preserved.

## Deployment and verification

- Compiled `Unit.cpp` and confirmed the Release map selected the replacement object for `Unit::HandleDummyAuraProc`. The combined deployed `worldserver.exe` SHA-256 is `9653BD1C405FF01A5D26EC7DAEA0115CDA9B14EC765889DCF56A576139984B41`. Its link also retains the Nythendra energy fix.
- The pre-fix raid added no new canonical crash file or `DBErrors.log` bytes. The rotation trace and source error evidence remain local. The log/crash baseline for the next client run is in `.codex/raid-rotation-2026-12-04/`.
- No separate autonomous gameplay or modeled test was run during the user-led flow. Live confirmation still needs a Blackout Kick with and without the bonus aura, including the extra kick and absence of new spell-ID-0 errors.

## Live retest at 14:43–14:47 Europe/Riga

The Mistweaver trace recorded 41 Blackout Kick starts and 27 Teachings of the Monastery spell starts, with no new spell-ID-0 errors in the server log. The trace did not record Spirit of the Crane's mana spell (210803), so the bonus path has source review coverage only. The client run added no crash report or `DBErrors.log` entry.

In this pull, Shadow and Elemental still had 88 and 70 movement-related cast refusals against the boss respectively before they died. The trace confirms the rejections on the repaired encounter. It leaves the contributing movement rules unresolved.
