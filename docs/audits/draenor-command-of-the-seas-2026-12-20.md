# Command of the Seas

The original Khadgar entry had an end relation for quest 39057 and lacked a start relation. Khadgar now offers it at the player's faction dock after The Final Assault. The other Khadgar placements share the entry and the native handlers check the actual dock and spawn.

The original level-two upgrade reward spell 187787 supplies the 96725 objective. The native credit and turn-in require the paid faction upgrade and the actual owned dock at level two or three. A player who takes the legendary quest after upgrading can recover the same objective from that saved state. Earlier completion flags without a genuine upgrade cannot produce the reward.

## Verification

- Counterfactual probes reproduced the missing offer after The Final Assault in both factions. The repaired probes tested the offer gate at both original dock spawns. Before upgrading, a bare objective credit and a saved complete status both failed to produce a reward.
- Both faction probes completed the native fleet missions and paid for the level-two upgrade. The original reward spell completed the active legendary quest immediately. Abandoning and reaccepting restored the earned objective. The foreman could not reward Khadgar's quest. Khadgar issued the reward once. The probes also completed both level-three upgrades.
- The Final Assault passed again from the camp offer through the original dock turn-in, including a paid character's missing objective recovery. The installed PE verified the dock admission and actual upgrade checks. Client markers, a full character relog and the five *Master vs. Commander* missions remain separate checks. [Command of the Seas](https://www.wowhead.com/quest%3D39057/command-of-the-seas) [Warlords Legendary Ring Guide](https://www.wowhead.com/guide/raiding/warlords-of-draenor-legendary-ring-guide)

## Deployment and diagnostics

The staged and installed executable SHA-256 was `138BEB1A9DE8260188AD42E04F54473BB5038FB954F39ED1BC429D5B1C6BB698`. The world updater recorded SQL 27 as `RELEASED` with SHA-1 `8FAB34778FD436351AE9DE979F988DCB46A37684`. The installed worldserver reached readiness and shut down with exit 0. No new crash reports, appended database errors, unexplained warnings or assertions appeared. Earlier isolated probes needed the released Khadgar placements and the original Bladefury prerequisite in the fixture. The mixed historical diagnostic log was preserved.

The archive `build-extractors/bin/Release/fixed/2026-12-20-draenor-command-of-the-seas` contains 221 verified files. Its manifest SHA-256 is `583A7790AF07E9FB2E9892D170BCD17E3FB1515BD16639C200FFBE1370B6FA2B`. Removing 12 redundant build files reclaimed 555,576,073 bytes. The deletion manifest SHA-256 is `5743AB79E5E518D0E7D86D865CF28CFEE0673092603774C6E6425AFDB7B8C6F1`. The current link inputs and two recent rollback pairs remain available.
