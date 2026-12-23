# Culuthas combat (20138)

Culuthas guards the crystal for *Full Triangle* 10276. The working spawn 25322 had a mana pool and all three template spells but used generic combat AI. The local TDB 735.00 world archive has twelve SmartAI rows for opening with Chain Felfire 37089, rotating Shadowfury 35373 and Sleep 36402, and varying movement with range and mana. The matching client 26972 spell data supplies Chain Felfire's chained damage, Shadowfury's damage and knockback, and Sleep's explicit target aura.

The migration restores the original ranges, cooldown windows and secondary-threat Sleep target. On aggro it establishes caster phase before attempting the opening spell. Low mana at or below 7% enables movement and changes phase, and recovery from 15% restores caster phase. The ranged casts wait for the current cast to finish, and movement decisions reevaluate the current range after a target moves. When Culuthas reaches home after evading, an additional SmartAI event resets his phase, timers and one-shot aggro event. The existing creature, spawn and crystal loot retain their native identities.

## Server verification

The baseline observed generic spell hits and chase at the intended caster distance. Two initial probes failed in their private fixture. The spell bonus store had not been initialized before generic spell damage, and the fixture loaded A'dal's unrelated Icecrown acceptance action without its quest chain. Loading the native spell bonus store and selecting the relevant A'dal action resolved those diagnostics. The original process, database disconnect and loader evidence is retained with the later tests.

The movement and mana assertions drive the real SmartAI event graph with controlled distances and resource levels. Full creature ticks separately execute the three native casts and their threat targets. The native evade test exposed a second defect: the ordinary return home did not reset the script phase or rearm its one-shot aggro event. With the new home event, run 13 passed close, middle and far movement, two mana depletion and recovery cycles, evade, and a new engagement with an out-of-range opener. The retained checks also passed both Triangulation arrivals, Full Triangle corpse loot with player and pet killing blows, quest abandonment and reacceptance, and A'dal's next offer.

The canonical Release applied the migration, reached readiness and shut down with exit code 0. The first readback found that one added SQL line used CRLF while the server's text reader hashed LF. Normalizing the file to LF matched the applied hash and all nine live assertions passed. The final native run, startup and live readback produced no new crashes, warnings, assertions or additions to `DBErrors.log`. The mixed historical log was retained.

The local archive `build-extractors/bin/Release/fixed/2026-12-22-culuthas-arcatraz-key/` contains 485 verified diagnostic files. The diagnostic manifest SHA-256 is `0151EAB2EAEC38F63D7D7D375C940832BDAC3ED23401863BC7F4B24BEA0296BB`. Six redundant Culuthas and Arcatraz test build files totaling 131,537,608 bytes were removed. The deletion manifest SHA-256 is `0DF967E07D1F8EF5F8F2B8BA5F02ECA0ABD44A5FBB423AA8AA54395181830E17`. All 214 retained files, including the canonical executable and recent rollback builds, matched their hashes after cleanup.

## Client verification

Client checks remain open for the approach, movement transitions, cast presentation, Sleep target visibility, evade and reengagement, and the following A'dal handoff.
