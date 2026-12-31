# Northern Barrens quest item abandonment

The level 1–100 backlog includes ten Northern Barrens quests with the same abandonment defect as the Southern Barrens batch. Each objective had original quest-only corpse loot, but its quest drop slots were empty. The native abandon packet uses those slots to remove the items from bags. The migration registers the original item and quantity in the first slot when the quest objective and empty drop slots match.

| Quest | Item and count | Loot creature entries exercised | Original giver and receiver entries exercised |
|---|---|---|---|
| 844 Plainstrider Menace | 5087 ×7 | 3244, 3246 | 3338, 34258 |
| 845 The Zhevra | 5086 ×4 | 3242 | 3338 |
| 850 Kolkar Leaders | 5022 ×1 | 3394 | 3389, 34841 |
| 851 Verog the Dervish | 5023 ×1 | 3395 summoned by Wyneth 34846 | 34638, 3389 |
| 852 Hezrul Bloodmark | 5025 ×1 | 3396 | 3389 |
| 855 Centaur Bracers | 5030 ×10 | 3275, 44170 | 3389 |
| 865 It's Gotta be the Horn | 46850 ×1 | 34829 | 3446 |
| 867 Harpy Raiders | 5064 ×6 | 3276, 3277 | 3449 |
| 876 Serena Bloodfeather | 5067 ×1 | 3452 | 3449 |
| 903 Hunting the Huntress | 5096 ×5 | 3415 | 3338 |

## Verification

`NativeNorthernBarrensQuestLoot.cpp` uses private world table shadows, original NPC placements, native combat and corpse loot, and the ordinary quest accept, abandon and reward packets. The unmodified item data reproduced retained loot in all ten cases, with the independent Wyneth fix loaded for that comparison. The repaired run applied both migrations twice and passed 15 routes. It checked the alternate givers, human and orc access to 865, player and pet final blows, partial stacks, reacquisition and turn-ins. The bracer stack carried through abandonment and reward of the other Kolkar quests.

The native test checked the current prerequisite gates for 860 and 28877 before seeding those two earlier reward receipts. On the same players it exercised the real 844 → 845 → 903 and 850 → 851 → 852 handoffs. Rewarding 867 auto-accepted 876. After abandoning 876 without a head, the player accepted 875, received one count for each of six native Witchwing Slayer deaths, and received the original auto-acceptance of 876 at the 875 turn-in. The item migration leaves the current offer and reward chains, loot rates and race masks intact.

Early probe runs omitted the event records used by the zone conditions and the invasion quest record used by a phase. The final probe loaded both original event records and the referenced quest. The live quest relations also showed that Halga offers 844 and Sergra offers 845. The final alternate route follows that handoff. The isolated MariaDB instance closed cleanly after removal of all 19 synthetic reward receipts.

Gameplay client acceptance, UI counters, group loot and physical turn-in are open for client verification. [Wyneth's separate respawn repair](wyneth-respawn-template-2026-12-31.md)

## Deployment and diagnostics

The canonical worldserver applied migrations 24 and 25, reached readiness, and accepted graceful shutdown with exit zero. The live readback confirmed all ten item and quantity pairs, the unchanged native Wyneth summon and spell rows, and respawn flags 257 on its caster installation row. The `RELEASED` updater receipts matched SHA-1 `21A89C498EBBA04B24CF5084AF944A4505D2E37A` for the item cleanup and `68ACF9AA13DD0DDCAA78ED67CFA890D10E65E381` for the Wyneth repair. The canonical executable and link map retained their hashes.

The final probes and canonical startup showed no new or changed crash reports, appended database errors, or unexplained server diagnostics. The active crash directory was empty and the mixed historical database log remained intact. The ignored archive `build-extractors/bin/Release/fixed/2026-12-31-northern-barrens-quest-items/` preserves 52 verified diagnostic files, including the original Wyneth duplicate-install counterfactual and the corrected probe runs. Its diagnostic manifest SHA-256 is `56566A917960DACDE78A6AE58B05B0CDCEEB156206239653A3C3014D2413B6B6`.

Cleanup retired the native probe executable, object and map and the superseded November 25 Scythe ownership staging executable and map. Five files accounted for 232,497,707 bytes. The deletion manifest SHA-256 is `944F877AD20575EE4946B3A3BCDDAC8D1D18DF012F23F2A8F7164DF72F9CA12D`. The distinct Scythe rollback and map for the old shutdown-crash investigation, two recent Twilight rollback copies, and the deployed final-link inputs were retained.
