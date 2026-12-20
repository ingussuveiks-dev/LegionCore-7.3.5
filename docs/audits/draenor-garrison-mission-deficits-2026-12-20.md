# Garrison mission chance with underleveled followers

The native mission chance used unsigned subtraction for follower level and item level before applying the follower’s contribution. Both deficits wrapped into large positive values and received the maximum positive contribution. Native land mission 247 reproduced 49% for a level deficit and 49% for a gear deficit, compared with 33% for a matched follower.

The level calculation now converts the follower level before subtraction. The gear calculation widens the weapon and armor sum and preserves the whole-number average before subtracting the required item level. The same native mission produced 0%, 11% and 33% for the three loadouts in both factions. All six retained faction land tutorial cases passed. The replacement ship fixture also completed a real 0% mission without quest credit, retained the same ship, and won the subsequent attempt after its original loadout was restored.

The release is shared with the replacement-destroyer fix. Its native results, installed executable identity and diagnostics archive are recorded with that release. [Replacement destroyer audit](draenor-replacement-destroyer-2026-12-20.md)
