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

## Phase transitions

The live phase definitions select 7005 for scenario indices 0–3, 7000 for 4, 7002 for 5–8 and 7003 for 9–10. Phase 7001 independently admits the rescue actors at index 7. The escort and ritual rosters use the actual full GUIDs of the relevant actor copies. They remove the previous phase's GUIDs and publish the next actors as they become eligible. The temporary solo party keeps its identity during a short phase gap. If no replacement has appeared yet, the roster can temporarily carry only the player and then add the new companions to the same party. It is destroyed only when the solo escort is no longer active or the player leaves. Client rendering during each phase switch remains unverified.

## Stage 6 client observation

The player reported starting The Maw of the Beast with all three companions. At 15:18:24 on 2026-12-11, the server logged a roster of zero and then three companions in the same second at scenario step index 5. At 15:18:54 it logged one companion, still at step 5. The screenshot shows Travard as the remaining companion and his mourning line after Efrina and Duvall fall, with Horrific Aberration still alive. This matches the authored sequence documented in a Legion walkthrough. [Blizzplanet walkthrough](https://warcraft.blizzplanet.com/the-silver-hand/)

The local encounter schedules the loss after a hit leaves the boss below half health. The boss kills the two prison companions, and the roster removes them on its next refresh. The screenshot and log confirm the three prison companions were published and that Travard remained after the scripted deaths. They do not measure original retail timing, verify individual attacks or heals, or show completion of the encounter. Passive inspection found no crash report or warning/error in the roster-change window. No gameplay changes were needed for this observed sequence.

## Stage 10 client observation

At 10% ritual progress, the player's screenshot shows all three available defenders in the client party and healing frames: Shieldbearer Anak in the tank slot, Lyanae and Kelissa Stilwell. Travard's departure from the party and his ritual command appear in chat. At 15:21:08 on 2026-12-11, the server published zero companions at scenario step index 9. It published three at 15:21:09. The client confirms that the ritual roster arrived after the phase change with individual health displayed and Anak selectable. The combat text shows healing on Kelissa. This frame does not establish whether the heal was cast by clicking her frame, whether all three attack, or whether the ritual and artifact pickup finish. Helda's placement remains open below.

The inspected 15:21:00–15:21:27 log window contained no warning or error. The crash directory was empty and DBErrors remained at 14,337 bytes. No additional runtime test was launched for this observation.

### Ritual progress in the Darkwalk and crypt

Two client screenshots show 39% in the Darkwalk, first with Mordoth alive and then after the player killed him. The read-only saved position in the same instance was about 67 yards from ritual Travard in straight-line distance and about 19 yards below him. A saved position cannot establish the exact live line of sight. After the player returned to the ritual room in the Tomb of Tyr, the client showed 42% and then 54% while the player stood still and Mordoth remained dead.

Once the ritual starts, Travard can dispatch the existing event 51838 once per second while his AI is able to perform the ritual and an eligible player is within 100 yards and in his line of sight. Mordoth's death does not advance this counter. The observed recovery is consistent with the participant being out of Travard's line of sight in the lower passage. Legion gameplay accounts describe staying in the crypt until the ritual finishes. No gameplay or runtime changes were made for the 39% report. These frames confirm progress resumed during the same encounter. [Blizzplanet walkthrough](https://warcraft.blizzplanet.com/the-silver-hand/) · [Blizzard Watch walkthrough](https://blizzardwatch.com/2016/06/13/lightsworn-silver-hand-artifact-questline/)

## Release

The combined Release link used the new Group, GroupHandler, SpellEffects and instance objects. The worldserver, link map and two canonical build archives matched the staged hashes after offline promotion. The worldserver SHA-256 is `8C159471707B0925997F3B15CA187F55B98CC9ACA65B9AA9FC315D500DDE3DE1`. Fourteen superseded or duplicate build files totaling 2,141,952,241 bytes were removed. The rollback, deleted-file manifest and final link evidence remain in `.codex/silver-hand-ritual-party-2026-12-11/`. The prior crash directory was empty and DBErrors remained at 14,337 bytes. No validation server was launched for the active client repair.

## Helda placement blocker

The Legion quest account names Helda the Breaker as the fourth defender. The live data has her creature name for entry 114242 and lacks a server template and spawn. The local matching Legion base and TrinityCore 735.00 and 1210.26091 archives confirm her identity and display models without a matching creature placement. No 7.3.5 packet or verified coordinates were found. The ritual roster recognizes a real phase-7003 Helda when data supplies her. This repair contains no guessed spawn or combat loadout for her. [Legion scenario walkthrough](https://warcraft.wiki.gg/wiki/The_Silver_Hand_%28quest%29)

### Legion 7.3.5 packet search

The local `store-debug-20260923.pkt` has a PKT 3.1 header for build 26972 and contains 69 login, store and hotfix packets. Decoding the record headers found no world entry, object update, creature query response, party or combat packets. The backup copy has the same SHA-256. The other nonempty game captures found in the local archive search belong to the separate 5.4.8 project.

The public Legion Preservation, TrinityCore and Legion 7.3.5 fork trees checked did not expose a matching capture. The 2020 LegionCore 26972 world dump contains Helda's WDB creature record and placements for Lyanae 106775 and Kelissa 114243, with zero placements for Helda. The Legion Preservation 26972 world release carries Helda's template and four models from build 25549, with zero placements for all three of those entries. TrinityCore's packet archive is restricted to its developers. [Legion Preservation world release](https://github.com/The-Legion-Preservation-Project/TrinityCore/releases/tag/TDB735.25051) · [TrinityCore archive access](https://talk.trinitycore.org/t/is-there-still-a-sniff-archive/33537)

Placement needs a build-26972 world-object record for entry 114242 during displayed Stage 10, scenario 1092 step index 9 on map 1539, with the actor's GUID and position/orientation or a trace of its summon. The same GUID in a party update and an attack, spell or damage record would establish her party and combat participation. The existing phase-7003 roster and combat assist hooks are in place. Helda's actual appearance, party frame and attacks remain unverified. This search changed no runtime data and ran no client or server test.
