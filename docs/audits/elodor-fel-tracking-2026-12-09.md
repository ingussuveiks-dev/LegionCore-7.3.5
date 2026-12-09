# Trust No One and Warning the Exarchs

## Repair

The original Exarch Maladaar at spawn 353241 force-casts 166832 on acceptance of 35552. This applies aura 166814, which publishes scene 815, package 965, with no custom timeout. The old server kept the aura and its scene after both abandoning and rewarding the quest. A late scene completion could still reach the rewarded quest's scene instance.

Remove the exact aura after abandonment and on reward. Its normal removal cancels the scene. The native acceptance spell, hideout's 30-yard sight cue 231017, discovery credit 82925, and Shadow Council Tome of Curses 233229 remain the progression path. The tracking effect still runs between discovery and the tome.

## Verification

- The pre-fix linked binary reproduced both stale-scene cases. The repaired staged and canonical libraries passed `Test-QuestObjectLootNative.ps1 -ElodorTrustNoOne` or its equivalent standalone probe in an isolated character schema. The probe exercised actual acceptance, scene publication, the distance guard, abandonment, rejection of late scene completion, reacceptance, repeated discovery, and the tome reward.
- The same run used the actual tome to accept 34791 and the phased Maladaar at spawn 353270 to reward it and accept 34789. The Warning the Exarchs conversation and Speaker for the Dead ritual remain separate checks.
- Canonical `worldserver.exe` SHA-256 `689F250E0582B27A18DC1C5A54E2CA25172CE654D4ED1D0EF7C4730CC76F8068` linked `scripts.lib` SHA-256 `AF1FFD66BBB341D4495A03DDD038877425439F5695FC5ECDE3EB845B39C8EF6F` and the existing `game.lib` SHA-256 `394D22124DCCAF488E6449BC1CCF0B134396E91412B30CFE1FC8F991C7A30DE8`. The linked map identifies the new quest callback. Both canonical servers reached readiness and exited gracefully with code 0. No new or changed crash, appended DBErrors, or unexplained server diagnostics appeared.
- Archived 98 evidence files under `build-extractors/bin/Release/fixed/2026-12-09-elodor-fel-tracking/`. Manifest SHA-256 `C5E2DB24183346A12A17ABC15572360836E52548CE4A0F11A766B90978A5D3E6`. Removed 28 regenerable files totaling 2,415,490,328 bytes, with cleanup manifest SHA-256 `18FEDD442089FAE8A95FA96058C2A63DD666EA13C6A128878E58D49400FDE99C`. The preceding runtime is retained in the local tracking rollback directory. The existing mixed diagnostic log was preserved.
- Client trail rendering, client reconnect, and Sister of Secrets combat presentation remain unverified. The quest's original required objective is discovery. The local quest does not require the separate kill. [Trust No One objectives](https://www.wowhead.com/quest%3D35552/trust-no-one) · [Warning the Exarchs](https://warcraft.wiki.gg/wiki/Warning_the_Exarchs)
