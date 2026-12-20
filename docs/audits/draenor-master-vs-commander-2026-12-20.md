# Master vs. Commander

Quest 39697 had an end relation and no offer. The original Khadgar now offers it at the player's faction dock after *Command of the Seas* and the owned level-two shipyard upgrade. The five original missions run in order as 633, 634, 750, 751 and 752. Native 7.3.5 data sets each to 150 Oil and 172,800 seconds. A genuine victory in each sea's blockade opens that sea for seven days. The local faction blockade alternatives retain their original mission identities. [Legendary naval mission guide](https://www.wowhead.com/guide/garrisons/shipyard/completing-naval-missions-for-the-legendary-questline) [Blizzard's December shipyard changes](https://www.bluetracker.gg/wow/topic/us-en/20042694760-subj-shipyard-changes-ahoy-dec-1/)

The final mission grants the carried Draenic Sea Chart through native inventory storage. Full bags leave the successful claim retryable. The reward requires both the completed mission sequence and the carried chart. Abandoning and reaccepting retains earned mission claims. Discarding the chart reopens the final mission once its sea is open. The two sea deadlines and ordered claim count persist on the owned shipyard plot.

## Verification

- Both faction counterfactuals reproduced the missing offer after the prerequisite. Both repaired probes used the original dock Khadgar and mission table. They verified arrival order, real Oil deductions, deadline admission, both sea victories, a deliberate lost mission and retry, expiry, abandonment, duplicate claim rejection, full bags, chart recovery and the original turn-in. The probes advanced elapsed fixture time and controlled mission odds to exercise the outcomes.
- The private character database saved stage five, both deadlines and the rewarded quest for each test character. The chart was consumed at turn-in. A full logout and login, natural mission odds, and the client mission list, markers and presentation remain separate checks.
- *Command of the Seas*, both paid fleet upgrades and *A True Naval Commander* passed again in both factions. The staged and installed executable checks traced the linked mission start, victory, chart storage and quest reward calls.

## Deployment and diagnostics

The installed executable SHA-256 is `DA70196A7ABA0C1E317D3F3664CFFC2B0C9EEAADBF8CA15803866E9E2F372B58`. The world updater recorded SQL 28 as `RELEASED` with SHA-1 `9671A863B6646B40EEB1CADFA7E84B8BE3F326F5`. The canonical worldserver and the private MariaDB both shut down gracefully with exit 0. No new crashes, appended DB errors, server warnings or assertions appeared. Two test invocations initially used an incorrect PE argument and an outdated test executable path. Both passed after their invocation was corrected. The mixed historical diagnostic log was preserved.

The archive `build-extractors/bin/Release/fixed/2026-12-20-draenor-master-vs-commander` contains 195 verified files. Its manifest SHA-256 is `9B43348B2101303E844F1C0D8CCFD52EF16819310E1C723AE8E94DAF83CBEDFF`. Removing 13 redundant build files reclaimed 558,202,972 bytes. The deletion manifest SHA-256 is `4F4E1F49D6C4BF2E899315F3D8E51A90CF874D438C64C0FE5FF1326CE5F5B424`. The current link inputs and two recent rollback pairs remain available.
