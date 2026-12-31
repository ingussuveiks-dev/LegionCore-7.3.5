# Twilight Highlands quest audit, 31 December 2026

This 1–100 continuation covers 50 quests in five batches of ten. It follows the Alliance recovery of Scouting the Shore into Bird Down! Bird Down! (`14e5549a8`) and the Horde recovery of the two Mo’ Better Shredder predecessors (`2c4d5f400`). The review used a fresh read-only export of the local world and hotfix schemas and the extracted Legion 7.3.5 catalog. It compared missing routes to the local TrinityCore references and checked the published Alliance and Horde routes where needed.

The six collection repairs below cover use of the placed sources, abandonment and delivery. The other 44 rows remain open for the specific reason listed. No client gameplay was performed in this review.

## 1. Alliance shoreline, Highbank and approach

| Quest | Finding |
|---|---|
| 27515 Roots’ll Do ’Er | Repaired. The 18 placed thorny stankroots use object and loot 205538. Deliver eight 61319 to Thordun 45172 after 27514. |
| 27516 Wings Over Highbank | Open. Giver 45172 and receiver 45167 are present. Native spell 85382 has effect 90 for credit 45767. Trace Thordun’s actual ride, the arrival cast and recovery after an interrupted flight. |
| 27537 Any Portal in a Storm | Open. After 27516, five cores 60333 drop from 44011 and go to 45173. Horde 26784 shares the item. Check eligible-group and pet/guardian kills and abandonment while holding the cores. |
| 27538 The Perfect Poultice | Open. Ten 60337 primarily come from 19 placed 204880 objects. Horde 26788 uses the same item and sources. Verify both factions and depletion when they collect at the same time. |
| 27545 The Way is Open | Open. The handoff from 45173 to 45167 has no explicit predecessor in the local quest addon. Check presentation against the end of the Highbank chain and active turn-in visibility. |
| 27177 Salvage Operation | Open. Nine 205250 placements can supply the eight 60857. A rare alternative is attached to 45182. Check eligibility before shared crate depletion, respawn and abandoned inventory. |
| 27302 Simple Solutions | Open. 45359 drops 60982, while the 205422 oil barrel template has no local placement. Recover evidence for the actual barrel interaction and its relationship to the creature loot. |
| 27303 Mercy for the Bound | Open. 45358 supplies five 60981 after 27301. Exercise player, pet and group kills, cleanup on abandon and delivery from 45362 to 45386. |
| 27433 Shredderectomy | Open. 45185 and 46098 both drop 61048. Exercise five parts, interruption/reacceptance and the transition to 27468 from 45168. |
| 28597 Burnin’ at Both Ends | Open. Twenty-seven placed 2404120 sources supply 64585. Check the offers on 49020 and 49252, depletion/abandonment and the transition to 28598. |

Alliance route references: [Highbank route](https://www.wow-pro.com/source-code-twilight-highlands-alliance/), [Wings Over Highbank](https://warcraft.wiki.gg/wiki/Wings_Over_Highbank), [The Way is Open](https://warcraft.wiki.gg/wiki/The_Way_is_Open).

## 2. Horde Dragonmaw Port, Slithering Cove and Krazzworks

| Quest | Finding |
|---|---|
| 26540 Dangerous Compassion | Open. 43191 provides the same bandage crate 58932 that 43193 receives. Check full bags, abandonment and reacquisition after 26538. |
| 26784 Muddied Waters | Open. After 26786, five 60333 from 44011 lead to 26798. Verify the shared Alliance counterpart 27537 when deciding inventory policy. |
| 26788 Cementing Our Victory | Open. Ten 60337 come primarily from object 204880, also used by Alliance 27538. Check the shared object and delivery to 44042. |
| 26798 Saurfang Will be Pleased | Open. 44024 offers it after 26784 and the local world lists receivers 14720, 39605 and 86832. Resolve the 7.3.5 portal destination and the phase of the receiving Saurfang. |
| 26840 Return to the Highlands | Open. 39605 and 86832 offer the quest after 26830, and it ends at 44169. The catalog could not resolve the placed offer. Trace the Orgrimmar portal and the applicable actor phase. |
| 27583 The Northern Flank | Open. The 44169-to-45982 breadcrumb points to 27584. Verify when Zaela offers it and how it interacts with the parallel shell collection. |
| 27584 Blood in the Surf | Open. 45984 and 45985 alias objective 45998 for a combined target of 15. Check native shared kill credit and the joint transition after 27586. |
| 27586 Shells on the Sea Shore | Repaired. Ten placed 205823 shells supply eight 61634. Restore a guaranteed item from an eligible shell and exercise the original giver/receiver 45983. |
| 27606 Blast Him! | Open. The published route requires both 27584 and 27586. There is no matching local acceptance gate. Trace conch 61928/spell 85784, the banner and mortar/death credit for 46009 before changing the sequence. |
| 28583 Krazzworks | Open. The handoff from 46090 to 48993 after 27622 provides and consumes patent 65613. Verify award once, retry with full bags and the 28588 follow-up. |

Horde route reference: [Dragonmaw Port, Slithering Cove and Krazzworks](https://www.wow-pro.com/source-code-twilight-highlands-horde/).

## 3. Dunwald, Thundermar and the Twilight Caravan

| Quest | Finding |
|---|---|
| 27647 Anything But Water | Repaired. After 27644 the three placed 206203 taps use loot 35326 for item 62317. Eoin 46175 starts and 46583 receives before 27649. |
| 27649 A Steady Supply | Repaired. The 206199 casks use active loot 35331, also referenced by unplaced 206292. Restore one guaranteed 62327 and keep delivery of six to either 46585 or 46627. |
| 27742 A Little on the Side | Repaired. Kegs 206295/206297/206298/206299 use loot 35335 for six 62331. Preserve the two original source-19 branches allowing 27720 or 28885 and the 27745 follow-up. |
| 27750 War Forage | Open. Three object entries 206289/206290/206291 share food 62324 with 27753 and 28862. Check loot eligibility and ownership across those active logs before revising cleanup. |
| 27753 Never Leave a Dinner Behind | Open. 48013 offers the 62324 route after 28369. The same 50 placed food sources are used by 27750 and 28862. Verify the applicable variant and abandonment with another active food route. |
| 27805 Small Comforts | Open. 206408, 206411 and 206410 each have one placement for a separate keepsake (62545, 62546 and 62543). Check each static source’s eligibility, chance and independent retry before 46814 turn-in. |
| 27814 Anything We Can Get | Repaired. 206389/206672/206673 use loot 35358. The fix covers the placed sources for eight 62511 and delivery to 46806. There are also creature sources 46851 and 47465. |
| 28090 Precious Goods | Open. 47458 and 47490 supply key 62926; objects 206674/206675 supply gate stone 62927. Check spell 88553 use, one-key consumption and Alliance turn-in 47492 before 28097. |
| 28104 Precious Goods | Open. Horde uses the same key and shared chests as 28090, with turn-in 47592 and next quest 28108. Check cross-faction use and retry with a consumed key. |
| 28862 Never Leave a Dinner Behind | Open. 48010 offers shared 62324, with receivers 48010 and 48175. The latter placement remains unresolved. Check the intended receiver phase and the interaction with 27750/27753. |

## 4. Krazzworks rescue, vehicles and assault on Highbank

| Quest | Finding |
|---|---|
| 28584 Quality Construction | Open. Item 65146 casts 92245, and native SmartAI credits 49451 on spell hit. Check the actual target guard, per-valve replay, wrong target and reacceptance. |
| 28586 Pool Pony Rescue | Open. Item 65162 casts 92317, and 49548 grants credit on spell hit. Verify target, ownership, rescue sequence and replay after another player acts first. |
| 28588 Wildhammer Infestation | Open. 48993 offers ten 49628 after 28583. Local data links this quest to 28589. Check normal and pet/group kills and convergence with 28584/28586. |
| 28589 Everything But the Kitchen Sink | Open. Local admission only identifies 28588 as a predecessor. The published route also requires 28584 and 28586. Verify an actual cannon seat and cast 92793 credit 49831, then kill credit for the 15 Stormtalons. |
| 28590 Reprisal | Open. This relay goes from 48993 to Patch 49378 and leads to 28591. Verify the actual transfer to the moving Skyshredder and re-entry after dismount or disconnect. |
| 28591 Off The Wall | Open. Patch 49378 requires 80 marksmen, 12 cannoneers and four cannons. Verify real turret control, kill attribution to its operator, and safe exit. |
| 28592 Parting Packages | Open. Item 64669 uses spell 91976. The current 49384 timer rows grant three different credits to nearby players without distinguishing the boat, keep and tower. Trace separate placement targets and actual detonations before changing the credit path. |
| 28593 Of Utmost Importance | Open. 64584 appears in linked loot 30087 and 36086 as well as an unlinked alias. Confirm which placed source belongs to the Highbank run and verify transfer of the same item into 28595. |
| 28594 Highbank, Crybank | Open. Patch 49378 starts ten 49023 and the quest ends at 49000. Verify kill credit and the role of this parallel objective in opening the ride to Krazzworks. |
| 28595 Krazz Works! | Open. 49000 points back to 48993 after 28593. This step both provides and requires 64584. Verify Newt’s ride, arrival/turn-in and that a valid delivery cannot duplicate or discard the previous quest’s item. |

Horde sequence reference: [Krazzworks and Highbank route](https://www.wow-pro.com/source-code-twilight-highlands-horde/).

## 5. Twilight Citadel and Glopgut’s Hollow

| Quest | Finding |
|---|---|
| 27500 Four Heads are Better than None | Open. Local data has a turn-in at 45669 after 27588 and shares four heads from 46017/46018 with 27608. Verify historical offer/variant eligibility before restoring a starter. |
| 27501 Four Heads are Better than None | Open. Local data has a turn-in at 45665 after 27590 and shares the same items with 27609. Verify the equivalent Horde variant and cleanup. |
| 27502 Up to the Citadel | Open. Alliance relay 45669 to 45796 requires commander 46076 and escort credit 46121. The latter has no traced spawn, spell or SmartAI credit in the current data. Trace the native escort. |
| 27503 Up to the Citadel | Open. Horde relay 45665 to 45675 requires commander 46117 and shares untraced escort credit 46121. Verify the Horde squad’s route and all participants’ credit. |
| 27608 Four Heads are Better than None | Open. Active Alliance offer at 45669 points to 27502. Verify exclusive use of the head loot with 27500 and prerequisite handling for 27502. |
| 27609 Four Heads are Better than None | Open. Active Horde offer at 45665 points to 27503. Verify exclusive use of the head loot with 27501 and prerequisite handling for 27503. |
| 27637 Just You and Mathias | Open. 45796 receives this breadcrumb but its starter is untraced. Verify whether the appropriate predecessor uses another Alliance quest ID before restoring the offer. |
| 27639 Just You and Garona | Open. 45675 receives this breadcrumb but its starter is untraced. Check the Horde counterpart and its relationship to 27638. |
| 28149 Whispers in the Wind | Open. Charm 63085 comes from placed 206786, five 63089 from 47728. Check independent source cleanup, pet/group credit and the transition to 28166. |
| 28166 Thog’s Nightlight | Open. 206839 is the placed source for 63107, with rare alternate 47770. Check the pickup and popup 28170 after genuine delivery to 47751. |

## Collection repair evidence

All six objectives have a unique objective item in the local world export. Their `ItemDrop` slots previously held zero, so native quest-log removal retained the collected quest items. The migration fills an unused slot with the original objective item and count. The object guard applies only to the matching placed entries, types and active loot IDs in Eastern Kingdoms map 0, Twilight Highlands zone 4922. It uses the existing active-quest and quest-loot checks for ordinary visibility/use and spell opening. Older unlinked loot aliases exist in the dump. The patched chances apply to the currently linked shell and cask rows, which the matching 7.3.5 archive records as guaranteed.

`NativeTwilightCollections.cpp` reproduced the old source admission and retained items for all six quests using the previous release object and the original data. The first fixture run reported three missing quest templates referenced by loaded conditions. Adding quests 38807, 40579 and 50242 to the fixture corrected the setup. The rerun reproduced all six expected counterfactuals without errors.

The repaired probe applied the staged migration twice on temporary table copies. Eight native routes passed, including both cask receivers and both faction prerequisites for the kegs. The probe checked the real quest acceptance packets, ready objects before acceptance and after abandonment, native opening spells, a replayed item-loot packet, required item counts and the final reward packets. Inactive and abandoned players left the objects ready. Reward consumed the original quantities. Client visibility, gathering animation, concurrent live players and the unchanged creature drop routes still need client coverage.

The final link used the new `GameObject.obj` and the installed executable contains the six new checks in `GetRequiredLootQuest`. The deployed `worldserver.exe` SHA-256 is `7AE29734C2046CCC23085FE7715684291C7360D5211B885EAC9F945A8B9C0D01`. The deployed map SHA-256 is `BC6491AC1489EFD4C257B70630059448B25FFB18DAB01ADEBA2672079BD8EE77`. The local MySQL updater registered `2026_12_31_02_twilight_collection_sources.sql` as `RELEASED` with SHA-1 `A9D4904A43EB5BE9911CCDB96F2F95A8E526DBD9`. A read-only query confirmed all six item/count pairs and both 100% loot rows.

The canonical worldserver reached readiness and exited gracefully with code 0. The isolated MariaDB also shut down with code 0 after removal of the synthetic reward receipts from each run. No new crashes, warnings, assertions or `DBErrors.log` entries appeared in the completed checks. The local archive `build-extractors/bin/Release/fixed/2026-12-31-twilight-collections/` preserves 87 initial diagnostic files, including the resolved fixture setup messages, and 47 files from repeating the tests on the final deployed build. Their manifest SHA-256 hashes are `A36238A02C4FADAC7BFE2640DA5FBD1C45C63578E4FEB76B53491A387083409D` and `99800EDAB1D1CDBE889C2007323D646A0BDE24D38E79818C8A94C81C8F7A972E`, respectively. The canonical historical error log was left intact.
