# Four Heads and the Citadel handoffs

The active Four Heads variants 27608 and 27609 and the automatic variants 27500 and 27501 share four unique quest items. The quest templates omit those items from the source-item cleanup list. Abandonment now removes one of each head when no other current variant needs them. An incomplete or complete variant already in the log retains its heads when the other variant is abandoned. The original turn-ins consume the heads and admit the corresponding Up to the Citadel route. [Four Heads quest progression](https://warcraft.wiki.gg/wiki/Four_Heads_are_Better_than_None)

The expected failing native baseline retained all four items on abandonment for both factions. The repaired native run exercised original corpses, actual player and pet kills, loot, native abandonment and inventory accounting. Signal the Attack's original self-turn-in automatically accepted 27500 and 27501 after the fixture supplied objective 46000. Both legacy Heads rewards admitted their actual Citadel successors. Already-accepted 27637 and 27639 turned in at Mathias and Garona. Their original offer trigger and the means of signaling the attack from the client remain open.

The installed Player object includes the new cleanup branch. Both final diagnostics and the canonical startup passed without changed crashes, appended DBErrors, warnings or assertions.
