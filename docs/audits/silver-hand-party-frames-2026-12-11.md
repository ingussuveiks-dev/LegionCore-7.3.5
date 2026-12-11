# The Silver Hand companion health frames

## Evidence and scope

The supplied Legion gameplay frames show Travard, Efrina and Duvall as selectable party units during the crypt entrance fight. The Legion walkthrough describes keeping those allies alive and losing Efrina and Duvall to the Horrific Aberration. The matching live data has three different, phased sets of those actors as the party moves from the entrance through the crypt and into the prison. The repository has no matching retail packet capture tying the three actors to the original join spell. This repair uses the existing 26972 party roster, full state and health update packets with the actual creature GUIDs. [Legion walkthrough](https://blizzardwatch.com/2016/06/13/lightsworn-silver-hand-artifact-questline/)

The instance begins publishing the escort roster after the validated entry gossip. A later stage can recover the roster for the active Paladin in the solo LFG scenario. The roster follows the authored actors in the current stage and excludes dead, despawned, hostile or out-of-phase actors. The instance records the actual prison deaths of Efrina and Duvall, so a later respawn cannot return them to the roster. The roster clears when the player leaves or the escort portion ends. The visible roster has no effect on the LFG or server player count, loot recipients, group invitations or quest-event dispatch. Each slot reports the live creature's current and maximum health. The party and raid spell checks resolve the same scoped actor and the client's selected GUID continues through native target, range, line-of-sight and cast checks.

## Build and client handoff

Five translation units compiled in Release. The final link selected the verified replacements for Group, GroupHandler, Unit, SilverHand and instance_silver_hand, with one archive member for each. The final map resolves the roster refresh and member-state request to those objects. The roster-only executable SHA-256 was `D41483D86D1174F6215AD6C727D226A3B5672FBC167CBFEE90CC211E862BC4F8`. Existing Unit.cpp signedness warnings remain visible. Passive production inspection found no new crash report or appended DBErrors. No server was started for the active client repair.

Client verification remains open for selection from all three frames, a real health change after healing, and roster updates on phase changes, companion deaths and exit. The active gameplay workflow deferred standalone native, regression and startup tests.

Seven intermediate objects and archives totaling 597,694,480 bytes were removed after the roster build. The roster shipped with the Keeper's Rest route repair in the combined worldserver. The deployment identity, rollback and cleanup are recorded in the [Keeper's Rest audit](silver-hand-keepers-rest-route-2026-12-11.md).

The subsequent client retest found that the Tirisfal camp's direct solo entry never creates the LFG group expected by this first implementation. The [solo party audit](silver-hand-solo-party-2026-12-11.md) records the cause and the corrected publication path.
