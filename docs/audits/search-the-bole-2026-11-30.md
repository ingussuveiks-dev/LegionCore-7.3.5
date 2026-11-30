# Search the Bole 26477

The Ashenvale Worn Chest 19022 at spawn 36093 uses original DB2 lock 89 with Wooden Key 5475 as its sole key. Crazed Ancients 3834 provide the key at the existing 50% quest loot chance. The chest contains one guaranteed Iron Shaft 5464. The existing lock verified the key but allowed a character with an old copy to open and exhaust empty shared loot. The Iron Shaft was also missing from the quest's temporary-item cleanup.

The chest now checks that the opening player is eligible for the original quest loot. Its exact map, zone and spawn identity limit the check to this Ashenvale chest. Native Lock 89, the Ancient's quest-only roll, the chest's ordinary timer and Shael'dryn's reward remain in use. Abandonment removes the temporary shaft and Wooden Key so the next attempt starts with a fresh objective.

- The isolated stock check reproduced the empty outsider activation using the native Wooden Key item cast and confirmed the original missing cleanup entry.
- The repaired check rejected a visitor with a residual key, rejected both a bare unlock spell and Pick Lock, looted the real key from a pet's Crazed Ancient kill, opened the real chest, removed the temporary items on abandonment, and repeated with the player's own kill. Shael'dryn accepted the Iron Shaft and Playing Possum 26478 was available from her afterward.
- The retained Cozzle test passed with its original key and Rogue lockpicking alternatives. The canonical executable SHA256 is `45A094105F682D9443AB5166CD6B029595650E3347B99C9794735AA0A403A0C8`. The live updater reports migration `2026_11_30_12_search_the_bole.sql` as `RELEASED`, hash `73264277C2406946035DBEB4D222D3282D3A775A`. The owned restart and graceful shutdown finished with code zero. Final probes and startup produced no new crashes, appended DBErrors, warnings, errors or assertions. The verified archive is `build-extractors/bin/Release/fixed/2026-11-30-search-the-bole/`.

Actual client looting, waypoint display and chest interaction remain separate checks.
