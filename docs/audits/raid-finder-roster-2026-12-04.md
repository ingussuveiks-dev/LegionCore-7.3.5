# Raid Finder roster and LegionBot preparation

Seat of the Pantheon needs 2 tanks, 5 healers and 18 damage dealers. The old queue search stopped expanding at five queued entries, even when the native raid entry allowed more. Search now uses the server raid ceiling and the existing per-dungeon compatibility checks still enforce the native roster. The slot counters now follow the larger sets considered by the matcher.

The previous scheduler reserved one bot login per second. Raid Finder can now reserve up to three pending bot logins from the same candidate query. Each new reservation is included in the role budget for the rest of the batch and every completed login goes through the native admission checks. Raid Finder fillers prioritize the highest compatible items under the existing equipment cap. Native join rejection details are recorded in the server log for raid fillers.

`LFGQueue.cpp`, `LFGMgr.cpp` and `LegionBotAI.cpp` compiled in Release. The final linker map identifies all three replacement objects and the canonical worldserver matched staged SHA-256 `CA63037BEDC37070C12F2E44400B9B8A0797ECB535DC72CA8D2939639274B87F` after deployment. The verified rollback pair and client check baseline are retained locally.

The user accepted a full Seat of the Pantheon proposal. The server admitted 24 bots from 13:22:41 through 13:22:53, a 12-second interval from first to last bot admission. Five other candidates were correctly denied by the native item level 890 requirement. Maiko's map 1712 load finished at 13:22:57.436. The client showed Ember offline, and the admission log showed the bot had been sent to Antorus instance 18 while the raid was bound to instance 19. The server also logged the previously recorded unhandled engine survey packet. `DBErrors.log` remained at 6,021 bytes, and the crash inventory matched. The first raid's original log bytes are retained under `.codex/raid-finder-instance-bind-2026-12-04/ember-transfer-rejection/`.

The matched-instance selection lock was limited to dungeon maps. Raid Finder now uses the same synchronized selection and group bind for its matched raid map. The initial staged build linked the replacement `MapInstanced.obj` with the queue and bot objects.

The replacement instance object was also linked into the subsequent periodic-assist build using the newest deployed game and scripts libraries. The canonical worldserver matched SHA-256 `D7B997055DC5127DE2578472F6FADD2D6CCA8C0663E4AA352959FE0BF474268E` after deployment. Full raid arrival remains pending.
