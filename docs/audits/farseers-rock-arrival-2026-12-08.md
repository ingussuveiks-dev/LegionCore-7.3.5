# Garrison Campaign: Farseer's Rock (32979)

Thrall already offered the quest at Frostwall. Both arrival actors existed in the creature catalog but had no world spawns. Local Legion quest POIs and native terrain place Draka 72230 on the rock at `6584, 4014, 108.372` and Farseer Drek’Thar 74253 below her at `6585, 3998, 92.5821`, both in area 6871. Facing was reconstructed. Arrival requires a living Horde player with the active travel quest, an unobstructed approach to the placed Draka and the actual nearby Farseer. The native objective and Draka's turn-in remain the same. In the Shadow of Giants and Eatercology both require a rewarded ritual.

- [Original Frostfire quest relationships](https://github.com/TrinityCore/TrinityCore/issues/15411)
- [Farseer's Rock objective and route](https://warcraft.wiki.gg/wiki/Garrison_Campaign%3A_Farseer%27s_Rock)
- [Campaign route observations](https://www.wow-pro.com/garrison-campaign/)

The isolated unfixed run reproduced Thrall's working offer and the absent arrival actors. The repaired run applied the SQL twice, loaded the actual Frostwall Thrall, accepted through the normal packet handler, checked distant and other-faction exclusion, abandoned and reaccepted the quest, triggered discovery twice, turned it in once and accepted Eaters of the Elements with all three ritual objectives empty. The probe used explicit map transfers and the native line-of-sight dispatch. Earlier test attempts used an insufficient Frostwall map fixture and missed an instance unbind during teardown. Those probe failures were resolved with the native InstanceMap and player unbinding. The passing baseline and repair had no new crash reports or unexplained diagnostics.

The current 26972 data also confirms the two Goren wave credits `145130 → 74359` and `149718 → 74360`, and the three ritual objectives include the actual Flaming Goren 74352. Contemporary records describe two waves, a further attack, Flaming Goren's death and the child appearing afterward. The ritual and later campaign stages, actual client travel, dialogue and scene playback remain open. The public gameplay recordings were located but their footage was not reviewed for this audit.

- [Recorded ritual sequence](https://wowpedia.fandom.com/wiki/Eaters_of_the_Elements)
- [Contemporary quest write-up](https://warcraft.blizzplanet.com/eaters-of-the-elements-warlords-of-draenor/)

Release linked the actual Frostfire object and both actor visibility and arrival callbacks. The deployed worldserver SHA-256 is `BFC4F885FC37F3C877343BC8AF05FC6D5D275EDCE1B873CC767EB1856C41A0DD`, the link map is `C7475A5D424DC69C8F6F180680D3E76B51BB1A1905D02B8D62AD134007EE1CA5` and scripts.lib is `A4A119AD084BE710409C975D61EF1C9B7E9926A74FB2DFC483FB5B5136F2150F`. Read-only live verification confirmed both placements, both script names and all three prerequisites. Migration `BAFB1B74415F19BD3C62E36B5D8006C8FDF4B68A` is RELEASED. Both canonical servers reached readiness and exited gracefully with code 0, with no new crash reports, warnings, errors, assertions or DBErrors entries.

The local archive `build-extractors/bin/Release/fixed/2026-12-08-farseers-rock-arrival/` contains 111 verified files. Its manifest SHA-256 is `0CE404E319FCEDF03AFE670F37664A105C08182967BDF39C8DA014909E5FE934`. Ten temporary build files were removed, freeing 1,089,053,838 bytes. The immediate rollback and prior mixed diagnostics were retained.
