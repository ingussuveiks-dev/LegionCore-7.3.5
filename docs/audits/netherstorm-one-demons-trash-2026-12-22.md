# One Demon’s Trash… (10234)

Mama Wheeler offers the quest after 10333. Objective 260100 requires ten Fel Reaver Parts 28551 and the next quest is 10235, *Declawing Doomclaw*. The sixteen original Scrap Field placements of 183935 use lock 1690 and loot table 20050. The 26972 lock data points to the collection skill handled by spell 3365. The local TDB 735.00 world archive confirms the original placements, template and a guaranteed single quest-only part. The working loot table used 99.4418%.

The migration restores the guaranteed drop and records the quantity of ten parts for native abandonment cleanup. The original shared Scrap Field parts admit a character who still needs the item on quest 10234.

## Server verification

The expected failing baseline reproduced ineligible opening and an item retained after abandoning the quest. The fixture first verified the original loot chance, then made the baseline roll deterministic to check abandonment.

The repaired fixture applied the SQL twice. It verified the prerequisite and accepted quest, left the source available after an ineligible opening, and let the eligible character collect from that same placement. The run covered repeat loot requests, partial abandonment, reacceptance, gathering ten real parts, opening denial after completion, native turn-in and admission to *Declawing Doomclaw*. Live readback verified all sixteen placements and the original source, drop, prerequisite and follow-up. The canonical startup, shared linker inputs and post-test diagnostics are recorded in the [Pick Your Part audit](netherstorm-pick-your-part-2026-12-22.md).

## Client verification

Client checks remain open for the collection animation, chest highlight, multi-player use of shared spawns and the visible handoff to Doomclaw.
