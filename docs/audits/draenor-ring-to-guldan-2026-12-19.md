# To Gul’dan!

The tower Khadgar offered quest 37964, but its original northern receiver 90233 had no spawn. The restored actor stands on the verified terrain outside Bladefury’s Command at `4164, 1814, 121.87`. This is just west of the existing quest marker at `4168, 1812` and in the area that contains the exterior approach. The historical TDB 735.00 starter relation for the same actor and An Inside Job 37837 was restored. The tier of the compound and the nearby original enemies remain as authored in the existing map and world data. [Historical progression](https://www.icy-veins.com/wow/legendary-rings-quest-line)

The baseline reproduced the missing receiver for both factions. The repaired native check verified the original Breaking Badness prerequisite, the tower offer, interaction from the grounded northern approach, the real turn-in reward packet and acceptance of An Inside Job afterward. A visitor and a player who had yet to turn in To Gul’dan could not start the infiltration. The infiltration itself and client traversal remain open.

Migration `2026_12_19_45_bladefury_khadgar.sql` is RELEASED with SHA-1 `7AFA4E62BC496F1D83CB7E0CD018E13C32F2C5A3`. The canonical executable for this data-only fix has SHA-256 `565A29913BDE746841CCF339C58B1CE7AB77C5FBAEAA01A7D6A3EC0D70C81547`. Startup reached readiness and graceful shutdown exited 0 with no new crash reports, appended database errors, warnings, errors or assertions.

The 68-file diagnostic archive is `build-extractors/bin/Release/fixed/2026-12-19-draenor-ring-bladefury-scout/`, with verified manifest SHA-256 `21F6659E282115D5EC50C88393FEA42A4979A713448E729B31B1BA269AE9F03C`. Cleanup reclaimed 407,281,633 bytes across eight test build files. Four synthetic quest reward rows were removed from the private snapshot.
