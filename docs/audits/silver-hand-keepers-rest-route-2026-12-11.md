# The Silver Hand Keeper's Rest escort

## Client observation and cause

The player confirmed that Travard, Efrina and Duvall reached the entrance and that the scenario entered Stage 3. After the first crypt enemy died, the three companions remained between points 4 and 5 of the crypt route. The client had already displayed Travard's departure line and still showed 0/1 for clearing the crypt. The supplied screenshot showed additional enemies inside the room. No live movement-slot snapshot was captured.

The entrance recovery applied to path 10993804 in Stage 2 only. The first Travard AI also uses an idle-slot waypoint generator for path 10993805 in Stage 3. A lost combat target can keep the active chase alive in front of this second path as well. The Stage 3 departure has already consumed its transition by the time the client displays the chamber-clearing line, and the script has no second gossip window in the middle of this path. The historical account places the room fight before G'norz. [Legion progression guide](https://www.wowhead.com/quest=42120/the-silver-hand)

The same recovery now expires a stale chase over the accepted, unfinished crypt path after the native victim selection sees no living target. Live enemies and stronger movement generators retain control. G'norz still starts at the actual last waypoint and only his owned death can grant the room event. The previous entrance recovery remains scoped to its issued route.

## Build and handoff

Release compilation passed. The staged executable uses the already verified group-frame game archive and a scripts archive with one updated SilverHand member. SHA-256 `D9BFADE9657A03EB03B1EBD7DE83E3A8646CB9BDF3CF73714A4C9AFF953D34A6`. Passive inspection found no new crash report or appended DBErrors. The client path after the first enemy, the remaining room fight and G'norz still require the user's retest. No standalone tests or agent-owned server were started for this active scenario repair.

The combined package supersedes the earlier roster-only package. The user stopped the running worldserver, and the canonical executable, link map and two build archives were promoted and verified by SHA-256. Matching rollback copies and the promotion manifest remain under `.codex/silver-hand-party-2026-12-11/`. Six obsolete staged files totaling 1,152,535,852 bytes and four verified deployment duplicates totaling 771,944,932 bytes were removed. The canonical `Crashes` directory was empty and its pre-existing DBErrors log was unchanged. Client verification is pending on the promoted build.
