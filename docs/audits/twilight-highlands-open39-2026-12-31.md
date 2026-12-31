# Twilight Highlands 39-quest follow-up, 31 December 2026

These are the 39 open entries from the [previous follow-up](twilight-highlands-five-batches-followup-2026-12-31.md). This pass used the live world rows, the extracted 7.3.5 spell, lock and item-effect data, both local TrinityCore archives and the existing quest regressions. Native tests used the server’s quest, item, loot, spell and actor handlers. No client gameplay was performed.

## Alliance shore and Drakgor

| Quest | Result |
|---|---|
| 27516 Wings Over Highbank | Open. Native spell 85382 has effect 90 for 45767, targeting the owner. Thordun 45770 and the standing 45172 are distinct templates. A legitimate flight summon, travel path and arrival cast remain untraced. |
| 27537 Any Portal in a Storm | Repaired. Five cores 60333 from 44011 now clear on abandonment. Native pet and player kills and turn-in at 45173 passed. The fixture supplies the preceding Wings reward to isolate this collection route. |
| 27545 The Way is Open | Open. 45173 and 45167 have the original relay. The local addon and acceptance conditions still have no prerequisite. Check the relationship to the opening of the Highbank portal before adding an admission rule. |
| 27301 Unbroken | Server verified. Accepted from 45391, reported to Yevaa 45362 in Drakgor, then accepted 27303. Before reward, Yevaa rejected the follow-up. |
| 27302 Simple Solutions | Repaired. Restored 20 matching barrel positions and lock 1691. Barrels yield one 60982, and the original 45359 corpse source remains usable. Both factions completed the quest with genuine loot and an abandonment retry. |
| 27303 Mercy for the Bound | Repaired. The 45358 hearts now clear on abandonment. Both factions reached the quest through a real 27301 reward and delivered five hearts to 45386. |
| 27433 Shredderectomy | Repaired. Tested genuine pet and player loot from 45185 and 46098, clearing the parts on abandonment, reward and admission to 27468. |
| 27468 Siege Tank Rescue | Client check remains. Current tests verified the transition from 27433 at 45168. The [existing server regression](siege-tank-rescue-2026-12-17.md) covers the defense and item delivery. |

[Simple Solutions and its two acquisition routes](https://www.wowhead.com/cata/quest%3D27302/simple-solutions)

## Dragonmaw Port and Slithering Cove

| Quest | Result |
|---|---|
| 26540 Dangerous Compassion | Server verified. Full bags blocked the crate offer, space allowed acceptance, abandonment removed the supplied crate, and 43193 accepted the reacquired 58932. |
| 26784 Muddied Waters | Repaired. Five cores 60333 from 44011 now clear on abandonment. Native pet and player kills, delivery to 44024 and acceptance of 26798 passed. |
| 26798 The Warchief Will be Pleased | Open after acceptance. The actual preceding reward now exercised the offer at 44024. Arrival through the historically used portal still needs to be matched to 14720, 39605 or 86832. |
| 26840 Return to the Highlands | Open. Local 39605 and 86832 start the quest after 26830 and 44169 receives it. Prove the Orgrimmar offer phase and return portal before narrowing the actor alternatives. |
| 27583 The Northern Flank | Server verified. Zaela 44169 offered the relay and Gralok 45982 received it and offered 27584. |
| 27584 Blood in the Surf | Server verified through reward. The 45984 and 45985 actors jointly filled the 15-credit objective through real player and pet kills. The 27606 convergence with the shell quest remains open. |
| 27606 Blast Him! | Open. The conch’s native 85784 effect sends event 26466 and requires focus 1689; local 205831 provides that focus. No local event rows handle 26466 and 46009 is already static. Recover the actual summon and mortar cycle and then exercise both beach predecessors. |
| 28583 Krazzworks | Server verified. Full bags blocked admission, one slot allowed patent 65613, and abandonment allowed it to be issued again. Captain Krazz received it and offered 28588. The fixture isolates this relay after the existing 27622 reward. |

[Blast Him encounter observations](https://www.getmangos.eu/forums/topic/11021-m3-twilight-highlands-status-of-quests/)

## Caravan and spirit route

| Quest | Result |
|---|---|
| 27745 A Fiery Reunion | Client check remains. Verified the 27742 addon prerequisite plus the two source-19 rewards already described in the [existing portal regression](elementium-depths-fire-portal-2026-12-04.md). |
| 28090 Precious Goods | Repaired. The Horde route now gates the shared chests by the active item objective and removes both items on abandonment. Real 47458 loot, key spell 88553, retry, delivery and 28097 acceptance passed. |
| 28104 Precious Goods | Repaired. The Alliance route passed with 47490, the same native lock and both item receipts. The key stays through opening and is consumed together with the stone at reward. 28108 was accepted. |
| 28170 Night Terrors | Open after the earlier acceptance check. Uchek’s 88981 and item 67537/88983 are distinct. All three shrines are placed, but their current aggro rows deliver nearby-player credit. Verify the spirit transfer and shrine eligibility before changing the credit path. |

[Precious Goods objectives](https://www.wowhead.com/quest%3D28104/precious-goods) · [Native key spell](https://www.wowhead.com/spell%3D88553/unlocking-twilight-caravan-chest)

## Krazzworks and Horde Highbank assault

| Quest | Result |
|---|---|
| 28584 Quality Construction | Repaired. Two genuine casts previously counted the same valve twice even after its existing action had sealed it. The spell-hit event now requires the caster’s active quest and the real valve’s open phase. The existing timer can still reopen the valve. |
| 28586 Pool Pony Rescue | Server verified. Real item casts at water level triggered aura 92335 and credited ten 49548 swimmers. Repeating on a rescued swimmer and targeting the giver awarded no further credit. The initial fixture had placed the player on the platform above the swimmer, outside the intended cast position. |
| 28588 Wildhammer Infestation | Server verified. The delivery test exercised the 28583-to-28588 offer. The combat test used ten 49628 deaths from player and pet killers through Captain Krazz’s reward. The later cannon quest’s convergence remains open. |
| 28589 Everything But the Kitchen Sink | Open. 92793 has a distinct boarding credit effect for 49831, and 49683 is placed. The native cannon seat/controller and admission after all three Krazzworks activities remain unverified. |
| 28590 Reprisal | Open. The placed 49378 receiver and native 28591 successor are present. No local transfer actor, vehicle or boarding script was found on the listed giver and receiver templates. |
| 28591 Off The Wall | Open. Preserve quotas 80/12/4 at Patch; the actual vehicle controls, attribution to a rider and return from the assault transport are unverified. |
| 28592 Parting Packages | Repaired. With the original site conditions loaded, the old boat cast gave boat credit to the planter and an unrelated bystander. The three original focuses are retained. The item now publishes a private package for the accepted quest and credits only its planter, once per site. Pending or abandoned placement does not grant credit. |
| 28593 Of Utmost Importance | Repaired. The placed 207259 chest in Highbank now yields one 64584 at its 7.3.5 chance. Its abandoned item clears and actual delivery to Newt was tested. |
| 28594 Highbank, Crybank | Server verified. Player and pet kills of 49023 filled the ten-credit quota and Newt accepted the turn-in. The relationship between this parallel objective and the extraction ride is still open. |
| 28595 Krazz Works! | Open beyond delivery. 28593’s item was consumed by Newt. The 28595 offer supplied one replacement, cleared it on abandonment, then supplied one on retry for Captain Krazz. The actual extraction ride remains open. |

[Three separate placement sites](https://www.wowhead.com/cata/quest%3D28592/parting-packages) · [Original Horde route](https://www.wow-pro.com/addon-horde-twilight-highlands-84-85/)

## Twilight Citadel and Alliance weapon launch

| Quest | Result |
|---|---|
| 27500 Four Heads are Better than None | Open. Period data lists this variant as turn-in-only at 45669, with 27588 in the addon. No matching extracted native quest-start spell was found. Keep the existing relation while tracing the automatic offer. |
| 27501 Four Heads are Better than None | Open. The equivalent variant ends at Cozwynn after 27590; published period data also lists no ordinary starter. Trace the automatic offer before adding a creature relation. |
| 27502 Up to the Citadel | Retained server repair verified. Reran the scoped private Alliance squad through navigation, actual Backhand defeats, reward and active 27636 follow-up. The prior audit missed the existing C++ actor path for 46121. |
| 27503 Up to the Citadel | Retained server repair verified. Reran the scoped Horde route through the actual squad defeats, reward and 27638. Client scene and dialogue still need a real traversal on both factions. |
| 27608 Four Heads are Better than None | Open. The current placed offer at 45669 and four heads from 46017/46018 remain. The Citadel fixture verified the dependent 27502 only after seeding its prerequisite reward. |
| 27609 Four Heads are Better than None | Open. The corresponding placed offer at 45665 is present and enables 27503. Complete the live corpse-loot and variant-overlap sequence before changing shared item cleanup. |
| 27637 Just You and Mathias | Open. Receiver-only entry 45796 remains. The current Citadel test follows and accepts 27636; no native start for 27637 was established. |
| 27639 Just You and Garona | Open. Receiver-only entry 45675 remains. The current Citadel test follows and accepts 27638; no native start for 27639 was established. |
| 28598 Aiming High | Open beyond previously verified acceptance. Native 91672 gives launch credit 49180. Item 64660 uses 91787, which summons 49212. Trace original cannon boarding, zeppelin focus, destruction and safe exit. |

[Turn-in variant 27501](https://www.wowhead.com/cata/quest%3D27501/four-heads-are-better-than-none) · [Existing Citadel escort repair](twilight-citadel-escort-2026-12-04.md)

## Evidence and scope

The Drakgor barrel loot and lock came from the matching 7.3.5 archive. Placement coordinates and rotations came from the local later TrinityCore archive and were checked against this server’s 7.3.5 map and area resolver for every barrel. Native collection used nine placed barrels and the original Captivator loot on each faction. The tests pinned creature drop odds only in the temporary fixture. The cannon-part chest and the two locked wagon chests keep their original native interaction, linked loot IDs and receivers.

The first package fixture loaded SmartAI conditions before gameobject templates, which dropped its three proximity conditions. The corrected baseline loaded those templates first and reproduced the narrower bystander credit bug. The paired native test covers a rejected distant cast, a single pending package per site, abandonment before the credit tick, distinct boat, keep and tower placements, a nearby unrelated player, replay rejection and Ticker’s original reward.

The expanded kill fixture initially omitted valid loot table rows for actors used for retained kill tests. Those rows were added to the temporary copy before repeating the tests. The production creature loot tables were untouched.

The materials, Highbank and valve migrations each passed two successive applications on temporary tables. The corrected materials baseline reproduced retained items and missing barrel placements. The corrected Highbank baseline reproduced bystander credit. The valve baseline reproduced two credits from the same sealed valve; the repaired run rejected the replay and accepted a legitimate cast after the original timer reopened it. Both Citadel factions and all eight retained shared-loot routes passed against the final NaN link inputs.

The deployed `worldserver.exe` SHA-256 is `9B27D1592592EB1A78AE41CBE4A39A0CE888FC9814780F8638716D7BEEA0C6FE`. Its map SHA-256 is `D8EFA3A29721EA70DB1A7254EE95C9C5EEBB8386C6AF54698689F2436E6EFC16`. The installed PE contains the two new static collection guards, the shared caravan check and the registered Highbank placement and owner credit paths. The read-only live comparison confirmed the eight quest item metadata changes, 20 barrels, original wagon lock and loot, the package script registrations and the two valve predicates.

| Released world migration | SHA-1 |
|---|---|
| `2026_12_31_04_twilight_spearwardens_and_materials.sql` | `FA19A02E347702DF7E769EC9084B4169189D1373` |
| `2026_12_31_05_highbank_parting_packages.sql` | `D0AC3C87D25C1749773A4C55380D120B485E8A2A` |
| `2026_12_31_06_krazzworks_valve_credit.sql` | `306E7DA02D142A25851EBD06ADDC626E341D4C3F` |

The canonical worldserver reached readiness and exited gracefully with code 0. The isolated MariaDB also exited with code 0 after removal of 33 synthetic reward receipts. No new crashes, warnings, assertions or `DBErrors.log` entries appeared in the completed checks. The verified archive contains 375 files under `build-extractors/bin/Release/fixed/2026-12-31-twilight-open39/`. Its manifest SHA-256 is `66263FB5B31DBE61B509AEB24B2958CB86D3A5A4BDBA5239A4ACBD83B2F47C9F`.
