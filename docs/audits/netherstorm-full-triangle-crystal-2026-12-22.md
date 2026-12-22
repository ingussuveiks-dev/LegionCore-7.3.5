# Full Triangle crystal (10276)

Wind Trader Tuluman offers the quest after *Triangulation Point Two*. Objective 256250 requires one Ata'mal Crystal 29026 from Culuthas 20138, which the player delivers to the Image of Nexus-Prince Haramad. The local TDB 735.00 archive lists Culuthas as the sole source and guarantees one crystal to an eligible player. The working database used 50.5761% for Culuthas, added a 0.0272% drop to Hound of Culuthas 20141 and lacked native quest abandonment metadata.

The migration restores the guaranteed quest-only item on Culuthas, removes the extra item row from the hound and identifies one crystal for native abandonment cleanup. Both creatures retain their other loot.

## Server verification

The expected failing baseline checked the original rates, then made the rare hound result deterministic in its temporary tables. The Hound of Culuthas yielded the crystal and the player retained it after abandoning the quest.

After the repair, the hound could no longer give the crystal and a player without the quest received none from Culuthas. The eligible player's pet and then the player completed one-hit kills on separate attempts. The item was granted by looting the correct corpse, reopening the corpse did not duplicate it, and abandonment removed the first legitimate crystal. The next crystal satisfied Haramad's native turn-in. The first repaired fixture projected only crystal rows, so the hound logged a missing loot table after the extra row was removed. The final fixture included both creatures' ordinary loot and passed with no new diagnostics.

## Client verification

Live client combat, corpse loot, the Stormspire handoff and group behavior remain open. The matching archive also contains a separate Culuthas combat script that is missing from the working template. Its combat and reset behavior require separate verification.
