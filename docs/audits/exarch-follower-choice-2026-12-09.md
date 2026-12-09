# Friend of the Exarchs

## Repair

Andren had a confirmation menu with no working selection handler. Rangari Chel and Vindicator Onaala had no configured candidate menu. All three original actors at the Altar of Sha'tar now handle the original selection spells. These record exactly one hidden choice and grant the main quest's selection objective. The native finalization spell at Naielle's reward recruits the stored choice. A later login can deliver the earned follower if the garrison was unavailable when the quest was rewarded.

| Applicant | Spawn | Selection spell | Choice marker | Reward spell | GarrFollower |
| --- | ---: | ---: | ---: | ---: | ---: |
| Apprentice Artificer Andren | 353351 | 171656 | 35626 | 166130 | 184 |
| Rangari Chel | 353350 | 171655 | 35628 | 166135 | 185 |
| Vindicator Onaala | 353352 | 171657 | 35629 | 166136 | 186 |

Andren and Onaala use the existing menus. Chel's missing menu 16741 was reconstructed from the unused neighboring slot and original greeting 24342, selection text 85039 and shared confirmation 85037. The chosen native tracking quest survives abandonment so Naielle can recover an already confirmed choice on reacceptance. [Original objectives and candidates](https://warcraft.wiki.gg/wiki/Friend_of_the_Exarchs)

## Verification

- The pre-fix Release probe reproduced all three missing choice paths. Its first run loaded unrelated mission links without their quest templates. Scoping that fixture's mission catalog produced a clean counterfactual for all three candidates.
- `Test-QuestObjectLootNative.ps1 -ExarchFollowerChoice` verified the actual Naielle and candidate packets for all three alternatives, including no choice before acceptance, declining, confirming, refusing a second applicant, abandon and reaccept, no recruit from premature finalization, the genuine Naielle reward, replay, and the Supply Drop offer. In the delayed delivery case it detached the fixture's garrison for the real reward, restored it, and invoked the actual login hook. The retained `-ElodorTraitor` test passed. Client confirmation rendering and a real logout and login remain separate.
- World migration `2026_12_09_20_exarch_follower_choice.sql` is `RELEASED` with SHA-1 `2B5D22A044DC4D48C7E79E710C664473D57C8765`. Its live receipt showed the three menus, their two admission conditions per option, and the native finalizer binding.
- Canonical `worldserver.exe` SHA-256 `96BAC7CFA9F06731AE518CAAA5A46B3AA277D5F6ED0E231432905B343529B369`, link map `1D646C542382C64F747B98A26C70B78D3BC9023A3EF324819AEBD41380C786BA`, `scripts.lib` `A16220D12A149A9BEB23855F24E7790576519BFA98E138D0243A6A9E89F77272`, and unchanged `game.lib` `394D22124DCCAF488E6449BC1CCF0B134396E91412B30CFE1FC8F991C7A30DE8`. The linked map identifies the native finalizer handler. The canonical worldserver and bnetserver reached readiness and exited gracefully with code 0. No new or changed crash, appended DBErrors, or unexplained diagnostic appeared.
- Archived 120 files under `build-extractors/bin/Release/fixed/2026-12-09-exarch-follower-choice/` with manifest SHA-256 `88E32E83F017E33F11C28F05CDDCF6041683E6641981469F924AE16E45A2A17F`. Removed 23 regenerable files totaling 2,059,994,752 bytes. Cleanup manifest SHA-256 `08D70CC34BD61763C714291F492FBDB7DF3DA2A679DFDC7A5877F737631A1FA0`. The immediately preceding build was kept for rollback. Existing mixed log history was kept.
