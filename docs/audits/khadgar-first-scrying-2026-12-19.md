# Eyes of the Archmage (35994)

The original casting option in Khadgar's menu 16796 had no start callback, and scene 840 and credit spell 169319 had no script binding. An eligible player could accept the quest and select the option without starting the scene.

The same Zangarra Khadgar used for the ring introduction now starts spell 169316 from casting option 1 for the accepted quest. The original client scene 840 uses package 997 and script 12359. Its authored sequence moves outside the tower, shows Gul'dan interrupting the spell and returns. Its waits total approximately 51.5 seconds. The route allows completion from 50 seconds through its 90-second deadline, within 40 yards of the tower actor. The outdoor scene point in the client script is about 30 yards from Khadgar. This implementation uses the existing scene presentation for the sequence. A period guide corroborates watching the interrupted spell after selecting the dialogue. [June 2015 route](https://www.wow-pro.com/draenor-legendary-ring-and-follower-quests/) · [Draenor ring guide](https://www.icy-veins.com/wow/legendary-rings-quest-line)

The server checks the actual scene instance and the same accepted quest attempt before allowing spell 169319's original objective 84690. Early completion, cancellation, logout and abandonment retire the attempt and let the player retry. The two rewarded prerequisites remain required and Khadgar's regular quest reward unlocks Fugitive Dragon (36000).

## Verification

The prior release inputs reproduced the missing scene with the real menu option. The repaired server probe used native gossip, scene and reward packets for Alliance and Horde. It exercised both prerequisite orders, early and canceled playback, duplicate selection and completion packets, the wrong scene instance, direct use of the credit spell, logout, abandonment and reacceptance. A player at the outdoor scene point completed playback while a nearby group member without an active scene kept an incomplete objective. Both players turned in at the tower and accepted Fugitive Dragon.

With the same migration loaded, the retained Khadgar's Task check passed both original faction scenes and the native ring rewards. Both native tests and the prior-release counterfactual finished with no new crash, warning, assertion or database error. The private fixture had no remaining synthetic rewards or items after cleanup and shut down with exit 0.

The canonical build reached readiness and shut down with exit 0 and no new diagnostics. SQL25 is `RELEASED` with updater hash `C75E9D7024480FF75FDCF7FADE02EDF11F676CBF`. Readback confirmed all three original packages, both credit spell bindings and the two prerequisites. The final link map confirms the new `Player.obj` and `zone_talador.obj` supply the scene handlers. Canonical executable SHA-256 `F2B4EE3E7D2BF6B3EB2D116DF8839A00D090FBA26A2DD386CA0C66B662139AFA`.

Archived 104 receipts under `build-extractors/bin/Release/fixed/2026-12-18-khadgar-first-scrying/`. Manifest SHA-256 `DE79E331C959AE9265414D06E6BD641F6B425EA8D7C56AAD87698A9822E2FDB8`. Removed nine temporary build files and two superseded rollback files totaling 761,523,944 bytes. Deletion manifest SHA-256 `D3FED8F67CF2441141D922923E2E41A1709D92506AE8B215E1406FEB142432F4`. Two recent rollback copies remain available.

Actual client rendering, audio, the onscreen transition outside the tower and the Nagrand rendezvous remain open.
