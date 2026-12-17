# Spirit Healer at the Maelstrom graveyard

The client reported releasing a spirit in the Maelstrom without a Spirit Healer. The Legion 7.3.5 WorldSafeLocs entry 5462 identifies the existing neutral graveyard for zone 7745 on map 1469. The live world data had no standard Spirit Healer in that map. The fix adds one ordinary entry 6491 at the existing safety location. It uses the template's native ghost visibility and spirit-healer flag 16384, with no phase restriction.

The database readback on 2026-12-17 confirmed one new spawn, 14690050, at (823.793, 1081.41, 49.1878), with template NPC flags 16385. The graveyard link remains neutral and uses the original safe location. The change did not modify any character or corpse records.

On 2026-12-17 the player confirmed that the Spirit Healer appeared at the graveyard and resurrected their character in the client. The deployment did not start a separate server or run an automated gameplay check.
