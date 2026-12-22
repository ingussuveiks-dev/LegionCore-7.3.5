# Triangulation Points One and Two (10269 and 10275)

The local TDB 735.00 world archive and the working database both link trigger 4473 to 10269 and trigger 4475 to 10275. The native 26972 volume centers agree with the database destinations of item spells 34830 and 34857. Both quests require their provided device and their own area objective. The original handler wrote progress and then called `AreaExploredOrEventHappens`, which logged a deprecation error and set quest completion directly.

The two existing volumes now dispatch through the shared `at_quest_arrival` script. Each accepted quest records only its exact area objective on entry, and ordinary quest completion checks the remaining item requirement. Reward validation requires the stored area objective even for an old complete log. A real return to the volume can repair that old log. The four existing arrival bindings keep their original trigger and objective IDs.

## Server verification

The expected failing baseline used both original items and reached each original volume. Both quests turned in, but the arrivals logged two deprecated handler errors. In the repaired run, casting outside the volume did not award progress, an unrelated visitor received no credit and repeated true arrivals left the objective at one. Both devices were consumed at the original turn-ins. Old complete logs without the area objective were rejected at the real receivers and became rewardable after genuine entry. The existing *Forgotten Pools* probe also passed its native exploration, legacy recovery, reward and next-offer checks. The other three retained arrivals were checked against their original linked objective IDs and script bindings.

The rebuilt player and area-trigger objects are linked into the native probe and canonical Release. The deployed binary SHA-256 is `D99778E82B1B3FB5D60B18B41EB1D14934ACC684798E6907D94D65EE46F1672B`. The PE check read all six linked arrival records from that executable. The canonical server applied the three Netherstorm migrations, reached readiness and shut down with exit code 0. Eight live readback assertions passed, including the `RELEASED` SQL hashes, original triggering relations and device and exploration pairs. Repaired and retained native runs, canonical startup, live readback and PE verification had no newly appended errors, warnings or crash files.

The refreshed static catalog covered 23,748 quests. The only changed finding was the abandonment cleanup flag for Full Triangle, reducing that candidate count from 2,851 to 2,850.

The local archive `build-extractors/bin/Release/fixed/2026-12-22-netherstorm-triangulation/` contains 119 verified diagnostic files. The diagnostic manifest SHA-256 is `362FE50E98FD76B2422D77C8D9E923FC84A73D4DB1466A88EA25AEEA68521DE9`. Ten redundant build files totaling 492,445,384 bytes were removed after the archive check. The deletion manifest SHA-256 is `AB05ED05A9A00B8355DBC3392E7F4F30B6CA7A41C9CCD007C9B8AD51B658710F`. All 214 protected files matched their recorded hashes after cleanup, including the active linker inputs, mixed historical database log and two newest rollback builds.

## Client verification

The client still needs to confirm the direction cues, the two approaches, the exploration notification and the turn-ins with Dealer Hazzin and Wind Trader Tuluman.
