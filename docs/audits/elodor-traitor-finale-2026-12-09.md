# The Traitor’s True Name

## Repair

- The old lens 233077 correctly advanced the placement and reveal. Once Othaar reached the old low-health threshold, his repeating SmartAI event restarted the transformation list on every update. The original 166672 summon never ran, leaving Othaar rooted and immune.
- The health transitions now run once per attempt. Othaar speaks at 75% and 60%, briefly shields himself, and transforms into the original Socrethar through 166672 at 40%. Socrethar starts with full health and retreats at 60%. Heavy hits preserve the intervening gates. The 2.5-second pauses used to sequence existing speech are reconstructed timing. [Encounter sequence](https://warcraft.wiki.gg/wiki/The_Traitor%27s_True_Name)
- The two early credit actions were removed. The actual 166692 Demonic Rift hit still dispatches the original threat-list credit and cleanup. Each actor now triggers the native script reset on evade, which replaces its current action list and restores its opening threshold. In particular, a normal stationary creature's home arrival does not by itself reset its SmartAI timed events.

## Verification

- The old Release binary reproduced the stuck transformation repeatedly after genuine placement and reveal. The native test reached all repaired thresholds through combat damage, verified the shield, interrupted both the middle preparation and the retreat by evading, retried both, and reached the actual Demonic Rift with a pet's finishing hit. It verified no early retreat credit, one final credit to the player, Socrethar's removal, and the original phased Maladaar turn-in and Naielle follow-up.
- `Test-QuestObjectLootNative.ps1 -ElodorTraitor` and the retained `-ElodorSpiritRitual` passed using the canonical Release libraries and an isolated character schema. Early probe failures revealed the missing evade reset and that the native Rift has a five-second cast after the closing dialogue. No new or changed crash, appended DBErrors, or unexplained diagnostic appeared in the successful runs.
- World migration `2026_12_09_19_elodor_traitor_finale.sql` was applied as `RELEASED`, SHA-1 `8731D761B60174CB6C43A3CFF6616B3905A6FD87`. The live receipt showed all four health thresholds and both evade reset rows. Both canonical servers reached readiness and exited gracefully with code 0. The SQL-only release used the existing canonical world executable SHA-256 `BC524AD0B8B21AEA2C9E6FAF94331168E9F324A8349DAD693221113825A2DA12`.
- Archived 240 files under `build-extractors/bin/Release/fixed/2026-12-09-elodor-traitor-finale/`. Manifest SHA-256 `BD7912012408DBA68EC1228910942863960B0C8D759E786962F954F99694C3E1`. Removed 18 regenerable files totaling 1,118,377,987 bytes. Cleanup manifest SHA-256 `974B767A3B4C7B44D5C4AC587B6F7F8D90CA301730E27BA2C58D243159BC7072`.
- Full client rendering and voice timing, the public encounter across independent groups, and the follower acquisition after Naielle's next offer remain separate checks.
