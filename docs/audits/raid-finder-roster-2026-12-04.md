# Raid Finder roster and LegionBot preparation

Seat of the Pantheon needs 2 tanks, 5 healers and 18 damage dealers. The old queue search stopped expanding at five queued entries, even when the native raid entry allowed more. Search now uses the server raid ceiling and the existing per-dungeon compatibility checks still enforce the native roster. The slot counters now follow the larger sets considered by the matcher.

The previous scheduler reserved one bot login per second. Raid Finder can now reserve up to three pending bot logins from the same candidate query. Each new reservation is included in the role budget for the rest of the batch and every completed login goes through the native admission checks. Raid Finder fillers prioritize the highest compatible items under the existing equipment cap. Native join rejection details are recorded in the server log for raid fillers.

`LFGQueue.cpp`, `LFGMgr.cpp` and `LegionBotAI.cpp` compiled in Release. The final linker map identifies all three replacement objects and the canonical worldserver matched staged SHA-256 `CA63037BEDC37070C12F2E44400B9B8A0797ECB535DC72CA8D2939639274B87F` after deployment. The verified rollback pair and client check baseline are retained locally. Client proposal timing, roster and arrival are pending.
