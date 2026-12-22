# Rightful Repossession (10267)

Gahruj 20066 offers the quest after receiving *Request for Assistance* 10266 from Khay'ji 19880. Objective 251741 requires ten Boxes of Surveying Equipment 28913. In Manaforge Duro, all 23 shared placements use template 184031, lock 1690 and loot table 20076. The Legion 26972 lock data uses the collection skill handled by spell 3365. The local TDB 735.00 world archive confirms those placements and a guaranteed single quest-only item. The working loot table used 99.3906% and the quest lacked abandonment cleanup metadata.

The migration restores the guaranteed single drop and sets the native cleanup quantity to ten. The server checks whether the player still needs the item before allowing them to open a matching shared chest in Netherstorm. The test uses the same chest for the denied opening and the eligible collection.

## Server verification

The expected failing baseline showed that a character without the quest could activate a shared chest and that a quest holder kept their item after abandonment. The fixture measured the original drop chance before using a deterministic roll for the baseline abandonment case.

The repaired fixture checked native admission before and after the preceding quest, denied the ineligible opening, then collected two items and verified that abandonment removed them. After reaccepting, the player stored ten items, left a spare chest available and turned in the quest at Gahruj. The native reward consumed all ten. The player received exactly one delivery package 28934 from Gahruj for 10268, lost it upon abandonment, received it again upon reacceptance and handed it in to the Image of Nexus-Prince Haramad 20084. Acceptance of 10269 then issued the first Triangulation Device 28962. The retained checks for 10206 and 10234 also passed.

The native and Release linker maps identify the tested `GameObject.obj` in `QuestLootChest::IsUnavailable`. The deployed `worldserver.exe` SHA-256 is `7577D700E644A06091FD17F9E208814F6477A0C3BCB488F4CC355112C8DD1BC4`. The canonical server applied the migration, reached readiness and shut down with exit code 0. Seven readback assertions passed, including the `RELEASED` SQL SHA-1, all 23 placements, loot quantity, quest relations and triangulation area-trigger relationships. Native, canonical startup, readback and catalog checks produced no new crash reports or unexplained server diagnostics.

The refreshed catalog covered 23,748 quests and changed the findings of only 10267. The abandonment-cleanup candidate count fell from 2,852 to 2,851. Static visibility remains on the review list. For the next two triangulation quests, the live area-trigger relations 4473/10269 and 4475/10275 match the local TDB 735.00 archive, and the 26972 DB2 trigger centers match the existing spell destinations. The controlled gameplay sequence ends with receipt of the first device.

The local archive `build-extractors/bin/Release/fixed/2026-12-22-netherstorm-repossession/` contains 106 verified diagnostic files. The diagnostic manifest SHA-256 is `ADB6E2EBDDBBFD71D1F935BD1612BA86BF3284734A8951391E644510D5B58BF1`. Nine redundant files from the native test builds, staged Release and superseded rollback totaled 492,375,498 bytes. The deletion manifest SHA-256 is `82AF1997AD2A08B02B1E511842F097D7455B72EE8B43777C5F1231E949F3599D`. All 214 protected files matched their recorded hashes after cleanup, including the active linker inputs and two newest rollback builds.

## Client verification

Client checks remain open for chest highlighting, opening, two characters using a shared spawn, the delivery handoff and triangulation marker display, travel and turn-in.
