# Fugitive Dragon (36000)

The original quest relations start the delivery at Khadgar's tower in Talador (83823) and end it with the Nagrand Khadgar (84702). The work database had the Nagrand actor template and quest relations without a spawn or a script that published the actor.

The rendezvous uses the original quest POI at `3528, 4931` on Draenor. Extracted 7.3.5 terrain places Khadgar at ground height 99.7583 and Chromie (84708) two yards away at ground height 99.7602. Their exact facing and Chromie's offset are reconstructed. The local point agrees with the historical crossroads route north of the Ring of Trials. [June 2015 route](https://www.wow-pro.com/draenor-legendary-ring-and-follower-quests/) · [Blizzard's original walkthrough](https://www.bluetracker.gg/wow/topic/us-en/19772280-the-road-ahead-legendary-ring-questline/)

The server publishes the original pair for each eligible player as they approach. They remain available through the reward and acceptance of The Dragon's Tale (36206). The person's active quest, their rewarded delivery during the handoff and progress into the first clue determine availability. The NPC interaction path checks the actor's owner, phase, line of sight and normal interaction range. Leaving the crossroads, abandoning the travel quest or logging out retires the pair. The tower acceptance, Chromie's greeting and Khadgar's trail directions use the original broadcast records.

## Verification

The original release inputs reproduced an accepted delivery with no Nagrand receiver. The repaired server probe used native quest packets for both factions. It checked the required scrying reward, the refusal of turn-in at the tower, each traveler's private pair, rejection of interaction with another player's copy, abandonment followed by reacceptance, logout recovery, repeat turn-in and cleanup after departure. Both travelers turned in the delivery and accepted The Dragon's Tale with all clues still pending. The dated native geometry probe checked both rendezvous positions and the broader trail anchors.

The first baseline fixture registered the retained Talador scene and credit scripts with two database bindings missing. The diagnostic wrapper caught both loader errors. The test now loads the actual released Talador migrations in private temporary tables. The corrected original-release counterfactual and repaired run had no new crash, warning, assertion or database error.

The retained scene test passed for both factions through the reward for Eyes of the Archmage and acceptance of Fugitive Dragon. The isolated fixture had no remaining synthetic rewards or items after cleanup and shut down with exit 0.

The canonical build reached readiness, applied SQL26 under updater hash `6FF546C1759B07AB56E5B084B209C3955C07B9D0`, and shut down with exit 0 and no new diagnostics. Readback confirmed the two script bindings, original quest relations and absence of public spawns for the rendezvous pair. The final link used the staged `Player.obj`, `zone_talador.obj` and `zone_wod_nagrand.obj`. Canonical executable SHA-256 `8938774B5D08B8B07E00B044FAACAB4675552B5CEDF961389BED07843AC6C632`.

Archived 125 receipts under `build-extractors/bin/Release/fixed/2026-12-18-nagrand-fugitive-dragon/`. Manifest SHA-256 `FB6F8E6603E03BC8A5DBA8DFD0D0614D2575B29E2A8E8753F4E77749BC191CD6`. Removed 18 temporary build files and two superseded rollback files totaling 1,169,035,049 bytes. Deletion manifest SHA-256 `F92E1ADD52C69EBA012C23FB0A618C16150B4DC6543036C454DB65CE4C402C74`.

Client travel, character visibility and speech playback remain open. The five clues, the Glade handoff and the Spirit of Kairozdormu encounter remain separate quest work.
