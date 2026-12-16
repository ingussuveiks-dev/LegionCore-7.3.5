# Draenor crafting work order follow-up

The server regression used existing 7.3.5 questgivers, employees and shipment collection chests on published garrison plots. It exercised the quest acceptance packet, the shipment order, the start objective, a collection attempt with a full backpack, successful collection after freeing space, a second collection attempt and the original quest reward packet.

| Faction | Quest | Garrison map | Plot | Workshop | Tutorial shipment |
|---|---:|---:|---:|---:|---:|
| Alliance | 36641 | 1331 | 18 | 76 | 114 |
| Alliance | 36642 | 1159 | 18 | 90 | 119 |
| Alliance | 36643 | 1159 | 18 | 94 | 120 |
| Alliance | 36645 | 1159 | 19 | 93 | 115 |
| Alliance | 36646 | 1159 | 18 | 91 | 116 |
| Alliance | 36647 | 1159 | 19 | 95 | 117 |
| Horde | 37568 | 1153 | 20 | 76 | 122 |
| Horde | 37570 | 1153 | 20 | 93 | 126 |
| Horde | 37571 | 1153 | 18 | 123 | 128 |
| Horde | 37572 | 1153 | 18 | 95 | 130 |
| Horde | 37574 | 1330 | 18 | 90 | 134 |
| Horde | 37575 | 1153 | 19 | 94 | 136 |

All twelve routes completed and awarded the correct item. A full backpack preserved the original order, and a repeated collection did not pay it twice. The test used the previously repaired shipment logic from `13ac8528a`. No additional game server or database change was needed for these routes.

The native test source is [NativeCraftingWorkOrders.cpp](../../tools/tests/NativeCraftingWorkOrders.cpp). The isolated run `workshops-01` exited successfully with no changed crash reports or newly appended server warnings, errors, assertions or DB errors. Each result applies to its listed building and plot. Additional plot and building layouts, including the first-rank Horde engineering workshop and level-three Alliance Alchemy Lab, and live client interaction have separate coverage.
