# Twilight Highlands remaining 17 cases

The [server follow-up](twilight-highlands-completion-2026-12-31.md) records the later repairs, deployment and remaining client checks.

| Quest | Server result and remaining check |
|---|---|
| 27516 Wings Over Highbank | Native gossip, two gryphon seats, actual flight, retry, Thordun's arrival and Kurdran's handoff verified. Flight path reconstructed from local geometry and the published sequence. Client camera, dialogue and traversal remain to be checked. |
| 27545 The Way is Open | Requires rewarded 27537. Talaa's offer, Kurdran's reward and the next offer verified using the native quest handlers. Both Alliance portal destinations checked. |
| 26798 The Warchief Will be Pleased | Requires both Dragonmaw assignments. Actual 82450 portal and Saurfang's report and next offer verified at the server. The local quest text still names Garrosh. |
| 26840 Return to the Highlands | Saurfang offers it after rewarded 26830. Portal 82621 and Zaela's reward verified. The test seeded the prior 26830 reward and checked the zone transition endpoints separately. |
| 27606 Blast Him! | Both prerequisites, original banner and conch, one shared boss, pet final blow and reward verified. Optional mortar behavior remains open. |
| 28170 Night Terrors | Actual Uchek gossip, native phase 395, Light of Souls, three shrine credits, retry and Buunu reward verified. Original screen and cave presentation remain for client traversal. |
| 28589 Everything But the Kitchen Sink | The three prerequisites, actual seat acknowledgment, native ammo, 15 Stormtalon credits and reward verified. The fixture used repeated respawns of a real Stormtalon. |
| 28590 Reprisal | Previous reward, moving Skyshredder, actual deck movement and Patch's turn-in verified. Captain Krazz's automatic cutscene and transfer remain open. |
| 28591 Off The Wall | Patch's aboard offer and the original turret seat were verified with faction and quest guards. The native rounds 91571 and 91574 are recorded for the turret but missing from its action bar. The staged slot repair loaded both spells. Aimed casts from the original deck failed line-of-sight checks at the tested passes, so the slot repair remains outside the updater. Combat and the original post-assault transfer remain open. |
| 28595 Krazz Works! | All three Highbank tasks now precede the offer. Item delivery, abandonment, the tower click, real gyrocopter flight, retry and Captain Krazz's reward verified. |
| 27500 Four Heads are Better than None | Signal the Attack's native self-turn-in auto-accepted this Alliance variant after the test supplied original credit 46000. Corpse loot, overlap, reward and Citadel handoff verified. Original attack signal remains unverified. |
| 27501 Four Heads are Better than None | The same Horde sequence verified from the original self-turn-in at the server. Original attack signal remains unverified. |
| 27608 Four Heads are Better than None | Alliance giver, two real ogres, four shared head items and abandonment cleanup verified. The downstream Citadel regression from the previous batch retained the 27608 path. |
| 27609 Four Heads are Better than None | The corresponding Horde giver, loot and cleanup verified. The previous native Citadel regression retained the 27609 path. |
| 27637 Just You and Mathias | A saved accepted legacy quest turned in at the real Mathias. Its original offer remains open. Prior native traversal accepts 27636 from the confirmed Alliance Citadel branch. |
| 27639 Just You and Garona | A saved accepted legacy quest turned in at the real Garona. Its original offer remains open. Prior native traversal accepts 27638 from the confirmed Horde Citadel branch. |
| 28598 Aiming High | Restored the original Flintlocke cannon prop and moving Skyshredder. The launch, lower-chamber explosive focus, detonation credit and escape remain open. The native IDs are 49180 for launch credit, 91787 for the item cast and 49212 for the explosion controller objective. |

Each deployed migration was loaded through the canonical updater. The linked binary was checked against the actual Player and Twilight Shores objects and the canonical worldserver reached readiness and shut down gracefully. The completed final regressions produced no changed crashes, appended DBErrors, warnings or assertions. The ignored archive retains the preliminary failures and their corrected reruns. The historical mixed DBErrors file was preserved. No in-game traversal was performed in this batch.

The unresolved turret line-of-sight evidence is retained in the local `.codex/twilight-open17-2026-12-31` workspace with the staged SQL, test source and reproduction executable. The native rounds failed against the actual Highbank defense at the tested route positions, including attempts from an upper-deck turret. No line-of-sight override was installed.

## Release and disk cleanup

- The installed worldserver SHA-256 is `F6DF4002B1A28BF6F6DDC8F9FB2899A4895E6FA39D6E046CEC22420D04FCB89F`.
- The isolated database shutdown exited with status 0. Its wrapper reported the preserved aborted connections from two earlier probe failures. The conch test's SQL comment split and the deck test's missing mmap setup were corrected before the final repaired runs. The private fixture had zero of the 39 synthetic reward receipts after cleanup.
- The local archive `build-extractors/bin/Release/fixed/2026-12-31-twilight-open17` contains 301 diagnostic files. The verified diagnostic manifest SHA-256 is `0B685067338B05412AF60BFF2D8B93D36C70242A84EF40AD381C633A2D298DA8`.
- The verified retirement manifest lists 63 removed build files and 2,968,270,789 reclaimed bytes. Its SHA-256 is `F033BAAB03CA45754C518BEA1A5BF37414C8F9C4F1CBFFAF19690C9A870C75`. The two recent rollback pairs, the final link objects and the unresolved turret reproduction were retained. Checksums confirmed the canonical binary, configuration, libraries and historical error log after cleanup.
