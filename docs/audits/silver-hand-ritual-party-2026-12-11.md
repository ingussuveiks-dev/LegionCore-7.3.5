# The Silver Hand party and combat by stage

## Stage review

The player reached Ritual Defense and showed only a Lyanae frame, with Lyanae dead. Their running build preceded the direct-entry solo roster change. Live data supplies aura 212218 only on Lyanae. Matching 26972 data shows that aura triggering 212162 every five seconds. The first effect of 212162 adds the caster to the player's party. The observed one-player non-LFG group is consistent with that native effect creating a real group for Lyanae alone.

| Displayed stage | Party and combat checked in source and data |
| --- | --- |
| 1. The Empty Camp | Travard introduces the expedition. The encounter roster starts after the validated ready gossip. |
| 2. Clearing the Way | Entrance Travard, Efrina and Duvall use the authored swim. They can assist a party member already fighting a crypt enemy. |
| 3. Keeper's Rest | The same three fight the crypt enemies. The last waypoint creates the owned G'norz and puts him in combat with Travard. Efrina and Duvall can assist. |
| 4. The Broken Ritual | The three companions remain available through the ritual briefing. The assist code does not start a fight during the briefing. |
| 5. Into the Dark | Phase 7000 replaces the trio with their procession copies. These copies can assist against the crypt enemies. |
| 6. The Maw of the Beast | Phase 7002 replaces the trio with their prison copies. They can assist against the Horrific Aberration. The native scripted deaths remove Efrina and Duvall from the party. |
| 7. Escaping the Prison | Travard remains after the siblings' deaths. The retreat does not acquire targets through the new assist code. |
| 8. Aid to the Fallen | Travard remains. The four phase-7001 Paladins are the separate heal and cleanse targets. Their existing rescue scripts remain responsible for their progression. The separate prison Mordoth can engage Travard, as recorded in the [Mordoth audit](silver-hand-ritual-mordoth-2026-12-11.md). |
| 9. Something is Coming | Travard leads the return to the crypt. The escort assist does not start a fight during this move. |
| 10. Ritual Defense | Shieldbearer Anak is the tank. The live phase 7003 contains Anak 106774/362046, Lyanae 106775/362045 and Kelissa Stilwell 114243/371010. They respond to the ritual's actual owned summons when they have no living target. The ritual's Travard is channeling. |
| 11. The Silver Hand | Ritual defenders remain in the roster until the artifact is acquired or the player exits. Existing wave and artifact advancement remain separate from party membership. |

The escort assist uses the player or an active companion's actual foe and admits only the enemies for that combat stage. The ritual uses only enemy summons owned by the exact ritual Travard. Assist preserves existing living targets, faction, phase, line of sight, AI, wound and charm checks. Verified faction template 1665 recognizes the encounter faction 16 as hostile. The repair uses native AI attacks, existing NPC spells and actual deaths. It assigns no new spell rotations or stage credit. Client verification of damage and targeting in every stage remains open.

Lyanae's exact ritual join effect refreshes the same scenario roster as the other defenders, retaining its native second spell effect. It no longer creates a persistent one-player group for that spawn. During the ritual, dead admitted allies have a dead frame with real health, and ordinary spell eligibility still applies. The core normally clears persisted one-member non-LFG groups at startup, including the observed legacy group.

## Helda placement blocker

The Legion quest account names Helda the Breaker as the fourth defender. The live data has her creature name for entry 114242 and lacks a server template and spawn. The local matching Legion base and TrinityCore 735.00 and 1210.26091 archives confirm her identity and display models without a matching creature placement. No 7.3.5 packet or verified coordinates were found. The ritual roster recognizes a real phase-7003 Helda when data supplies her. This repair contains no guessed spawn or combat loadout for her. [Legion scenario walkthrough](https://warcraft.wiki.gg/wiki/The_Silver_Hand_%28quest%29)
