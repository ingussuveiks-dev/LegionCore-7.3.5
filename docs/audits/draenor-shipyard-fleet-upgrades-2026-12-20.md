# Upgrading the Fleet and Naval Domination

The original shipyard foremen had end relations for both fleet upgrades and no start relations. Both quests used native criteria trees, while the shared mission criteria could also count land missions. The dock persisted only its base building and the follower panel advertised ten ship berths at every level.

The original Alliance and Horde foremen now offer Upgrading the Fleet after their respective blockade and Naval Domination after the first upgrade. Successfully completed naval missions count toward the first 15 victories. Only native naval treasure missions count toward the next 25. Earned victories are saved with the actual dock and count when the quest is accepted again. The original costs, rewards and native criteria objective are retained.

Quest reward saves the new dock tier with the original payments and reward receipt. The three DB2 shipyard buildings give six, eight and ten berths. Queued work orders reserve a berth and older confirmed orders remain deliverable. Existing fleets and their ships are preserved. Previously rewarded upgrade quests restore the corresponding building on load. The old generic achievement counter combined mission categories and completed mission rows could be purged. Earlier unrecorded victories cannot be recovered from that counter.

## Verification

- Counterfactual probes reproduced the missing offers at both legitimate foremen. The repaired probes used the native gossip, mission start, completion and reward handlers and the two real mission categories. They exercised 14/15 and 24/25 boundaries, rejection before the original mission completion time, foreign faction rejection, paid tier upgrades, native blueprint rewards, a repeated reward request and capacity changes. The longer ordinary missions used elapsed original start times in the private fixture. The two test players' saved data contained dock building 207, counters 15 and 25 and their four faction-specific reward records.
- Both faction blockades, equipping quests, naval commander tutorials, destroyer tutorials and replacement destroyer quests passed against the final-link objects. The actual tutorial transports and destroyers went through their timed orders and native mission claims.
- Interim private native probes exposed a missing spell proc initialization in the fixture during the actual reward spells. The repaired fixture loaded the canonical proc tables. The successful probes completed with exit 0 and no new crash reports, appended database errors or unexplained server diagnostics. The earlier MariaDB disconnect messages are preserved under `build-extractors/bin/Release/fixed/2026-12-20-private-fixture-shipyard-upgrades`. Its manifest SHA-256 is `D0B7E6D6B4CCFFB998B43B37BA426CC073B1CF222F9E01D3A45F9D493DB47288`.
- Client markers, the fleet panel and character reconnect with old or over-capacity fleets remain open for client verification.

## Deployment and diagnostics

The staged and installed executable SHA-256 was `C2FB93C3D437C7D75025832B8D72259694A308971F33A97EBD08B7F0A2EF9ECE`. The PE checks verified the victory accounting, protected upgrade reward and order capacity paths in both copies. The world updater recorded SQL 25 as `RELEASED` with normalized SHA-1 `B718B32D9A5481F78990BED75957423E7D7F4E0B`. The installed server reached readiness and shut down with exit 0. No new crash reports, appended database errors or unexplained warnings or assertions appeared. The mixed historical database log was preserved.

The archive `build-extractors/bin/Release/fixed/2026-12-20-draenor-shipyard-fleet-upgrades` contains 305 verified files. Its manifest SHA-256 is `6A8572D450BC4F70532DC768BCBDB47F42A1B619965C6DA69DAB779DB6CDE055`. Removing 22 redundant files reclaimed 757,563,728 bytes. The deletion manifest SHA-256 is `74C8CDC3D3E02719C28468425AB05AAAF208A7136A0F78C19473F3495B1CA2CB`. The current link inputs and the two most recent rollback pairs remain available.

The content inputs came from matching Legion client DB2 tables, the local TDB 735.00 archive, original quest and objective text and the guide descriptions of the two shipyard upgrades. [Wowhead shipyard guide](https://www.wowhead.com/guide/garrisons/shipyard) [Icy Veins shipyard guide](https://www.icy-veins.com/wow/garrison-shipyard-complete-guide)
