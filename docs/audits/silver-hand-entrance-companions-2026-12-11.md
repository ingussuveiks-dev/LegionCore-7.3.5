# The Silver Hand entrance companions

## Underwater route

The player saw one companion turn above the cave entrance during the swim. Only Travard and Duvall reached the barrier with the player. A Legion walkthrough and the supplied frames show Travard, Efrina and Duvall together for the entrance fight. [Legion walkthrough](https://blizzardwatch.com/2016/06/13/lightsworn-silver-hand-artifact-questline/)

The live database places Efrina 106371/361893 and Duvall 106370/361894 in the same initial encounter phase as Travard 106429/361895. The old follower movement repeatedly calculated a route directly to an offset beside the moving Travard. A follower could choose a shortcut across the bend while Travard used the fixed 11-point underwater path. The original Stage 2 gossip now starts that same path for both exact companion spawns. Each switches back to its original follow angle only after its own waypoint generator finishes and resolves the original live Travard in the same scenario. The base combat, incapacitation and healing remain in use. The path change does not teleport an actor or grant scenario credit.

Release compilation and staging link passed. The deployed executable matches SHA-256 `0BED928688A8DB0A9C1EAD7F60191698085A53B85E5FFE221BBD339CA97B0FAC`. The client still needs to confirm both swimmers reach the entrance, including progression after a combat or healing interruption. The new route starts from the entrance gossip, so a replay that already consumed the gossip must begin before that selection.

No server was launched for the active client repair. Passive inspection found an empty `Crashes` directory and the pre-existing 14,337-byte `DBErrors.log` unchanged. The final link used the staged scripts archive and canonical game archive. Seven redundant files totaling 1,314,431,210 bytes were removed after the deployed executable and link map matched the stage. The local deletion manifest and rollback copies for the two deployments remain in `.codex/silver-hand-stage2-client-2026-12-11/`.

## Group health frames

The reference frames show real selectable group frames for all three NPCs. Matching 26972 `SpellEffect` exposes effect 190 for adding a creature to a player's party, including 212162 with `MiscValue=1`. Aura 212218 triggers 212162. The reviewed Silver Hand scripts, live conditions and SmartAI lack a producer attaching this chain to the three entrance actors. No matching 7.3.5 packet was found establishing the spell, exact join timing, or roster transitions through actor replacement and companion deaths.

The core's `AddCreatureMember` adds a roster slot, but the normal roster serializer marks this creature slot offline. The effect 190 handler also returns immediately for an existing member before reaching the leave branch. Directly adding these slots would change the solo LFG group's member count and leave cleanup unresolved. Retain the observed original frames as an open requirement pending matching roster evidence and verified cleanup. Server logs and the compiled swim change do not establish group-frame behavior.
