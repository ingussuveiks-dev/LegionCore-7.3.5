# Twilight Highlands quest follow-up, 31 December 2026

This 1–100 follow-up covers the 44 open entries from the [previous 5×10 review](twilight-highlands-five-batches-2026-12-31.md) and six adjacent quests. The review used the live world tables, the extracted 7.3.5 catalog and the local 7.3.5 and current TrinityCore archives. Eleven quests received a loot or abandonment repair. Thirty-nine entries still need the checks listed below. No gameplay client was used.

## 1. Alliance shoreline and Highlands approach

| Quest | Finding |
|---|---|
| 27516 Wings Over Highbank | Open. Spell 85382 explicitly awards credit 45767. The placed 45172 has no local script, SmartAI or gossip menu to connect the ride to the credit spell. Trace real boarding, arrival and interrupted travel. |
| 27537 Any Portal in a Storm | Open. Alliance collects 60333 from 44011 after 27516. The same cores also serve Horde 26784. Keep this inventory change separate until the encounter and both faction routes are exercised. |
| 27538 The Perfect Poultice | Repaired. Ten 60337 come from shared 204880/31293. The Alliance route begins at 45172 and ends at 45173. |
| 27545 The Way is Open | Open. 45173 starts and 45167 receives the breadcrumb. The live addon and source-19 rows provide no preceding gate. Verify when it should appear after the parallel Highbank objectives. |
| 27177 Salvage Operation | Repaired. Nine underwater 205250 sources provide eight 60857 to Lieutenant Emry 45170. The matching archive confirms one guaranteed item. |
| 27301 Unbroken | Open. 45391 starts the relay to Earthcaller Yevaa 45362 and passes to 27303. The relay has no kill/item objective; the relevant check is entry access and the receiver marker in Drakgor. |
| 27302 Simple Solutions | Open. The 7.3.5 archive maps barrel 205422 to loot 34655 with guaranteed 60982. The local barrel has no placed source and the local creature 45359 drops the oil. Verify historical placement and terrain before adding barrels. |
| 27303 Mercy for the Bound | Open. The 27301 reward gates 45362 to 45386. Creature 45358 provides 60981. The kill, group entitlement and abandonment route still need a native replay. |
| 27433 Shredderectomy | Open. Both 45185 and 46098 can drop 61048. Verify native credit and inventory cleanup before the restored rescue offered by 45168. |
| 27468 Siege Tank Rescue | Open for client verification. Existing server repair uses commander credit 45580, defense 45581 and item 61282. Latest follow-up rechecked addon 27433 and giver/receiver 45168. [Existing rescue regression](siege-tank-rescue-2026-12-17.md). |

## 2. Horde Dragonmaw Port, Slithering Cove and food supply

| Quest | Finding |
|---|---|
| 26540 Dangerous Compassion | Open. 43191 provides 58932 after 26538 and 43193 receives it. Test admission when bags are full and legitimate reacquisition of the same crate. |
| 26784 Muddied Waters | Open. Horde requires five 60333 from 44011 after 26786. 26798 is the local follow-up. Check ordinary death, pet/guardian ownership and same-item abandonment with the Alliance variant. |
| 26788 Cementing Our Victory | Repaired. Horde can take ten 60337 from the same 204880 sources as Alliance and deliver them to 44042. Alliance characters collect the same item through their own accepted quest. |
| 26798 The Warchief Will be Pleased | Open. This is the live English title for 26798. Verify which of receiver templates 14720, 39605 and 86832 applies to the actual portal arrival and which presentation should appear by phase. |
| 26840 Return to the Highlands | Open. 26830 is the local prerequisite. 39605 and 86832 start the quest and 44169 receives it. The exact placed Orgrimmar offer and Dragonmaw Port return portal remain unverified. |
| 27583 The Northern Flank | Open. The live 44169-to-45982 relay links to 27584. Verify its offer alongside the parallel shell collection and the later convergence. |
| 27584 Blood in the Surf | Open. 45984 and 45985 both map to objective 45998. Verify the combined quantity of 15 and the effect of rewarding either beach quest first. |
| 27606 Blast Him! | Open. 45983 offers it without a local source-19 gate. 46009 already has a placed spawn. No matching 85784 spell-script or conditions were found in the local export. Trace banner selection, actual conch/mortar interaction and the 27584/27586 prerequisite pair before repairing it. |
| 28583 Krazzworks | Open. 46090 gives 65613 for delivery to 48993 after 27622. Check a full-bag retry and the 28588 transition. |
| 28873 Another Maw to Feed | Repaired for food admission, abandonment and delivery. A previously active War Forage log can share the stack. The current daily offer conditions and broader Bloodgulch unlock still need verification. |

[Horde shoreline route](https://www.wow-pro.com/source-code-twilight-highlands-horde/) · [Another Maw to Feed](https://www.wowhead.com/quest%3D28873/another-maw-to-feed)

## 3. Thundermar, Glopgut’s Hollow and the caravan

| Quest | Finding |
|---|---|
| 27745 A Fiery Reunion | Open for client verification. The local addon requires 27742 and source-19 conditions also require 27743 and 27744. Earlier native coverage verified real portal credit 46677 and controller 62394. [Existing portal regression](elementium-depths-fire-portal-2026-12-04.md). |
| 27750 War Forage | Repaired. 46319 takes ten 62324, with the three Thundermar sources now quest-only. The Horde daily variant retains the stack if the story quest is abandoned while both logs are active. |
| 27753 Never Leave a Dinner Behind | Repaired. 48013 still requires the 28369 reward. Alliance can collect the shared food without deleting the stack needed for an active 28862. |
| 27805 Small Comforts | Repaired. Roses 206408, doll 206410 and hammer 206411 grant one matching item each. All three are independently collected, cleared on abandonment and accepted by 46814 after retry. |
| 28090 Precious Goods | Open. Live race mask identifies this as the Horde route, with receiver 47492 and follow-up 28097. Verify key 62926, native use spell 88553 and the shared chest for stone 62927. |
| 28104 Precious Goods | Open. Live race mask identifies this as the Alliance route, with receiver 47592 and follow-up 28108. Verify the shared lock and one-key consumption on retry. |
| 28149 Whispers in the Wind | Repaired. 206786 reliably supplies the charm and the existing 47728 corpse path supplies the breath. Both quest items clear on abandonment. Delivery to Thog 47751 opens 28166. |
| 28166 Thog’s Nightlight | Repaired. The pedestal 206839 is restricted to the active quest. The Light of Souls clears on abandonment and the real reward opens 28170 at Thog. |
| 28170 Night Terrors | Open beyond acceptance. Native acceptance at Thog after 28166 passed. Uchek’s menu 47826 and spell 88981 have active-quest gates. Verify the spirit transfer and shrine credits 47838/47839/47840. |
| 28862 Never Leave a Dinner Behind | Repaired for shared food handling and delivery through placed 48010. The alternate receiver 48175 and any wider Thundermar daily unlock remain unverified. |

[Four uses of Wildhammer Food Stores](https://warcraft.wiki.gg/wiki/Wildhammer_Food_Stores) · [Thog’s quest sequence](https://warcraft.wiki.gg/wiki/Thog%27s_Nightlight)

## 4. Krazzworks and Horde Highbank assault

| Quest | Finding |
|---|---|
| 28584 Quality Construction | Open. Tool 65146 uses 92245 and 49451 credits the spell hit. Check real valve-target restriction and replay against already sealed valves. |
| 28586 Pool Pony Rescue | Open. Item 65162 uses 92317 and 49548 credits the spell hit. Need to distinguish a legitimate rescued labourer from an invalid or repeated cast. |
| 28588 Wildhammer Infestation | Open. Ten placed-actor kills 49628 follow 28583. Verify attribution and the convergence with the two Krazzworks utility quests. |
| 28589 Everything But the Kitchen Sink | Open. 28588 is the only explicit local prerequisite. Native 92793 credits cannon boarding 49831. Trace valid seating, the Stormtalons and the remaining story prerequisites. |
| 28590 Reprisal | Open. 48993 directs to Patch 49378 and 28591 follows. The actual boarding transfer and recovery on the moving assault transport remain untraced. |
| 28591 Off The Wall | Open. Patch’s turret quotas remain 80/12/4, using 49124/49025/49060. Verify real vehicle hit/kill attribution, exit and controls after a disconnect. |
| 28592 Parting Packages | Open. Found all three placed spell focuses 301320/301321/301322 and source-22 conditions at groups 1/2/3. Their event IDs 0/1/2 match the loader’s offset. The timed update path goes directly to the actions; trace native summon 49384 and owner-bound site credit before changing this path. |
| 28593 Of Utmost Importance | Open. The two linked loot tables for 64584 serve different objects (204091 and 207259). Confirm the correct Highbank placement and preserve the subsequent delivery. |
| 28594 Highbank, Crybank | Open. 49378 starts ten 49023 and 49000 receives them. Trace the relationship between this kill route and the 28595 extraction offer. |
| 28595 Krazz Works! | Open. 28593 gates the handoff from 49000 to 48993. Both the start item and required item are 64584. Test transfer, replay and the actual return ride. |

## 5. Citadel routes and Alliance Highbank assault

| Quest | Finding |
|---|---|
| 27500 Four Heads are Better than None | Open. This Alliance ID only has the turn-in at 45669 after 27588. Compare its four head objectives with the placed offer 27608 before considering a new starter. |
| 27501 Four Heads are Better than None | Open. This Horde ID only has the turn-in at 45665 after 27590. Compare the legacy offer with 27609 before changing the four shared head items. |
| 27502 Up to the Citadel | Open. 27608 leads to the Alliance route with commander 46076 and escort credit 46121. The latter still has no traced real escort finish event. |
| 27503 Up to the Citadel | Open. 27609 leads to the Horde route with commander 46117 and shared escort credit 46121. Verify actual squad follow/arrival separately. |
| 27608 Four Heads are Better than None | Open. 45669 is a placed offer and receiver. Both head pairs come from 46017 and 46018. Verify player/pet kills, proper variant selection and the 27502 handoff. |
| 27609 Four Heads are Better than None | Open. 45665 offers the corresponding Horde route before 27503. Test delivery and exclusive use of the shared items with 27501. |
| 27637 Just You and Mathias | Open. Local relation still lists only receiver 45796. Trace which Alliance Citadel branch, if any, offers this breadcrumb in 7.3.5. |
| 27639 Just You and Garona | Open. Local relation still lists only receiver 45675. Verify whether the legitimate lead-in uses 27638 or this ID. |
| 28597 Burnin’ at Both Ends | Repaired. The 27 placed powder barrels supply ten 64585. Native acceptance at 49252, delivery at 49020 and the 28598 offer passed. |
| 28598 Aiming High | Open beyond acceptance. 49020 now accepted the player after real powder delivery. Targets 49180 and 49212 require the cannon launch and destruction on the zeppelin; neither was exercised. |

[Highbank powder barrels](https://warcraft.wiki.gg/wiki/Cannon_Powder_Barrel) · [Burnin’ at Both Ends and Aiming High](https://www.wowhead.com/cata/quest%3D28597/burnin-at-both-ends)

## Repair and verification

The local world had no abandonment entries for these eleven quests. Six object loot rows used fractional probabilities despite matching 7.3.5 rows that yielded one guaranteed item. The active food loot table 35330 had its quest-required flag cleared. The migration restores the six probabilities and the food flag on the linked rows. The core applies the usual quest-source availability check only to the scoped placed objects in map 0, zone 4922. Muck and food availability uses the native quest-item lookup so that either faction can be eligible through its own quest.

The four food quests share item 62324. Removal keeps that stack while any of the other three quests is still active, including an alternate quest ready for turn-in. The last abandoned quest clears its food. Native rewards continue to consume the ten food items normally. The existing daily and story admission conditions were preserved. Published sources indicate that the daily pool opens during later story progression, and the precise unlock requirements for both factions need separate verification.

The paired native regression compares the old and repaired binaries and uses the same isolated quest, actor and loot data. The old routes reproduced the retained items and allowed food pickup with no quest. The repaired routes exercised nearby source use, denied use before acceptance and after abandonment, loot packet replay, original rewards, both food factions, an incomplete and a completed alternate food quest, and reacceptance after abandonment. The Thog probe kills 47728 and takes its real corpse loot; the temporary fixture pins that unchanged creature drop to 100% to avoid a probabilistic test. It exercises both of Thog’s deliveries and native admission to 28170. The powder test ends at the native 28598 acceptance.

The migration was applied twice to the isolated tables. All eight repaired route comparisons passed, and the previous six-quest suite passed all eight retained routes against the same final link inputs. The installed PE uses the rebuilt `GameObject.obj` and `Player.obj`, with the new source guards and the four-quest protection in `TakeQuestSourceItem`. The first PE verifier used a scan window too short to reach that protection; the corrected verifier checked all five constants in the final player function.

The deployed `worldserver.exe` SHA-256 is `5D64509ECCB05442291BD3B02EB5F421622E39A4EAB91832DF835347B54035B4`. Its map SHA-256 is `E3E9BAF53F369F745D610F17650636A76D7337667B5CA92CE75E546445BD3E17`. The updater registered `2026_12_31_03_twilight_followup_loot.sql` as `RELEASED` with SHA-1 `FA7F11E16F095BAB3BE4277CB5E8FFA1A1E61755`. The live table comparison confirmed all eleven quest templates, the six guaranteed object rows, the shared food flag and the original breath drop chance.

The canonical worldserver reached readiness and exited gracefully with code 0. The isolated MariaDB also exited with code 0 after removal of 17 synthetic reward receipts. No new crashes, warnings, assertions or `DBErrors.log` entries appeared in the completed tests. The 141 archived diagnostics are under `build-extractors/bin/Release/fixed/2026-12-31-twilight-followup/`. Their manifest SHA-256 is `0E35ED96D2911452BA91F8DA892A2FA1028F8B79D286667847B0F675263E8C0E`. Client visibility, concurrent player interactions and the rest of the two follow-up quests remain open.
