# The Silver Hand solo party frames

## Client failure and cause

The player restarted into the combined Keeper's Rest and party-frame build and reported that none of the three companion frames appeared. The active executable matched the installed SHA-256 `D9BFADE9657A03EB03B1EBD7DE83E3A8646CB9BDF3CF73714A4C9AFF953D34A6`. Read-only inspection found the active quest in map 1539 with no saved group membership or instance bind. The Tirisfal camp's event object 2612 explicitly admits a solo player, assigns scenario 1092 and calls `TeleportTo` directly. Its lookup of dungeon 1249 validates the route. It does not go through the LFG group creation path. The earlier roster implementation required `Player::GetGroup()` to return a solo LFG group, so this entrance never published the NPC roster.

## Solo publication

The scenario now sends a temporary instance-category `SMSG_PARTY_UPDATE` for its ungrouped player. It uses a distinct Party GUID subtype keyed to the actual instance, the player's current party sequence and the same phased creature GUIDs as the established roster and healing policy. The scenario supplies the roster on escort start, phase transitions and valid roster requests. It clears the instance party data at departure or when the escort roster ends. The LFG path continues to use its existing group packet. The temporary solo roster uses no `Group` object, character-database membership or LFG registration. The client API uses the instance group as the default category when it is present. [Party API](https://warcraft.wiki.gg/wiki/API_GetNumSubgroupMembers)

The existing full member-state request, live health deltas and scoped party spell checks now admit the ungrouped scenario player through the same instance roster. Exact scenario, active quest, phased actor, hostile and dead checks remain. Party creation does not change scenario progress. A bounded server diagnostic records a sent roster on a scenario roster change. It confirms the send, while frame rendering, clicks, health changes and exit cleanup require the client.

## Checks and promotion

Release compilation passed for Group, GroupHandler and instance_silver_hand. The linked map resolves creation and clearing of the solo roster to the new Group object and the stage refresh to the new instance object. Each modified archive member is unique. The staged world executable SHA-256 is `CAD073071F81081D712E53122AA6B06A006B805C69D4AB2901FC7CBDE4B7898D`. Passive inspection found no new crash report or appended DBErrors. No standalone validation server or regression was run during the active client session.

Five intermediate files totaling 598,102,406 bytes were removed. The solo roster was deployed as part of the [combined ritual and phase-handoff release](silver-hand-ritual-party-2026-12-11.md), which superseded this staged package.
