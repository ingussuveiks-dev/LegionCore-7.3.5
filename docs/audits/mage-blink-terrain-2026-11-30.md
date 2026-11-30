# Mage Blink on water and stairs

Legion build 26972 loads Blink 1953 and Shimmer 212653 with leap effect 29, caster target 1, forward destination 55 and a 20-yard radius. The fixture used the linked Release libraries, native spells, extracted maps/VMAPs/MMAPs and the real near-teleport acknowledgement handler. One Goldshire cast used ordinary cast admission; the remaining cases isolated destination behavior with triggered casts.

The original landing selection used total elevation change and the endpoint of a walking navigation path. On water, it could drop a swimmer to the lake bed or snap them upwards. Near the surface it could shorten the leap before the path was built. On stairs, the single elevation limit could stop a leap early even when a player had continuous walkable support ahead.

Blink and Shimmer now trace water and shore segments with the caster's phase-aware static and dynamic collision. In open water the landing preserves the swimmer's depth or stays on the surface when water walking. Stepping from water to land requires reachable ground. The dry route uses the trace only when the ordinary destination was shortened and the trace finds more traversable slope. The spell still uses its native near teleport and acknowledgement. The existing tutorial ship and Violet Hold routes retain their earlier selection logic.

| Native case | Before | After |
| --- | ---: | ---: |
| Water walking on Crystal Lake, Stone Cairn Lake, Lake Everstill, Ratchet and the Stagnant Oasis | 2.00–8.00 yd | 20.00 yd on the surface in each place |
| Wading and swimming out of water, leaping into shallow or deep water, swimming near the surface or submerged, touching the lake floor, and falling just above water | Depended on position and depth | 20.00 yd on the tested clear routes |
| Crystal Lake with a closed and then open door model | | 1.00 and 20.00 yd |
| Violet Citadel stairs from below | 4.00 yd | 20.00 yd, 13.47 yd higher |
| Violet Citadel stairs from the upper landing | 3.09 yd | 20.00 yd, 11.30 yd lower |
| Violet Citadel stairs from partway down | 4.00 yd | 20.00 yd, 14.54 yd lower |
| Violet Citadel stairs toward a solid obstacle and directly into the railing | 4.00 and 0.39 yd | 18.00 and 0.39 yd |

The final native probe passed 110 measured casts at Goldshire, four cave and mine locations, five bodies of water and the Violet Citadel. The dry cave routes include full leaping distance along open passages and shorter endpoints toward walls. The separate boost deck probe passed on both actual ship models. Neither final run generated a new crash report or appended a warning, error, assertion or DBErrors entry. Earlier failed fixture runs isolated missing login database initialization, a read-only conflict in the disposable session's account cleanup and omitted page-text loading. These were corrected in the harness before the final run. Measurements and final diagnostics are retained under `.codex/blink-terrain-20261130`. The earlier diagnostics were copied with verified hashes to `build-extractors/bin/Release/fixed/2026-11-30-blink-native-fixture`.

The staged Release executable hashes to `6AE1798FFD5357EF53B1A19752A5CD47E442E20B60C5631D6470489672DEA3A9`. Its link map includes the new function in `game:Spell.obj` and the previously staged Azuregos helper in `game:SmartAI.obj`. The user's worldserver was active once the Blink binary was ready. Client movement, presentation and other locations remain open to retest on the deployed build.
