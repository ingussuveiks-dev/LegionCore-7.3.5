# Bramblestaff and Three-Tooth

Quest `25027` starts and ends with Corporal Teegan (`38871`, spawn `90229`). The quest provides Bramblestaff `52073`. Its build 26972 spell `73141` has a dummy effect. On the original database and executable path it completed the cast without summoning a vine. The existing direct combat route could still kill Three-Tooth.

The item now accepts the living original Three-Tooth (`38941`, spawn `90293`) while the caster still needs her objective. Native `73136` summons Merciless Jungle Vine `38942`. The creature uses native vehicle `588`. The script waits for actual boarding, stuns living Deviate Crones nearby, then executes its passenger through the normal creature death and reward path. The original tap determines eligible group credit. The crones retain their two separate death objectives. Canceling the attempt releases Three-Tooth and removes the summon. Three-Tooth retains the existing SmartAI combat rows and the ordinary combat path.

The local SkyFire history (`c377bc5b20`) pointed to the missing dummy handler and vehicle `588`. This implementation uses the Legion native spell and seat, a real passenger acknowledgement, and the original kill reward path. The archived 4.3.4 data and player reports support both the staff and ordinary combat routes. [Cataclysm quest and contemporary player reports](https://www.wowhead.com/cata/quest=25027/you-flicked-a-fine-vine-to-leaf-me)

## Server verification

- `Test-QuestObjectLootNative.ps1 -BramblestaffBaseline` reproduces the completed item cast with no actor summon and the matriarch still alive.
- `Test-QuestObjectLootNative.ps1 -Bramblestaff` uses the real acceptance and item packets. It rejects a crone as the staff target, verifies boarding, abandons with the original passenger still seated, then repeats the cast after the native ten-second cooldown. It observes one delayed native Three-Tooth objective, both crone deaths including a pet final blow, and Teegan's reward choice removing the staff.
- Canonical `worldserver.exe` SHA-256 `1DFDDADF5920C1DD97FC92DBB0AD55D42C00298A8AC909D68370E3F85B57BD9B`. Both factories linked from `SCRIPTS:zone_the_barrens.obj`. The canonical updater applied `2026_12_01_17_barrens_bramblestaff.sql`. The server reached ready and exited cleanly after graceful shutdown. No new crash, stderr, or appended `DBErrors.log` entry was observed, and protected runtime files kept their hashes.
- The resolved fixture setup failures, baseline, repaired runs, link inputs, and canonical startup evidence are archived locally under `build-extractors/bin/Release/fixed/2026-12-01-bramblestaff/` with hashes. Early fixture attempts underestimated the native cast time, advanced the wrong actor's event queue, or omitted native combat proc and loot loaders. They are retained as diagnostics for the successful run.
- The deletion manifest records eight retired native/staging build files totaling 1,134,785,253 bytes. The immediate rollback executable and map are retained.

The vine animation and actual two-client interaction remain client checks.
