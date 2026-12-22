# Triangulation Point One marker (10269)

The original marker 20086 stands at the center of area trigger 4473 in Manaforge Ultris. The local TDB 735.00 world archive places the actor in normal phase and assigns invisibility aura 34840 through its creature addon. The matching 26972 device spell 34830 detects this invisibility. The working spawn 24220 used phase mask 2, and its spawn action could not apply the aura because it required an invoker that the spawn event does not provide.

The migration restores normal phase and the original addon aura on the existing actor. It removes the invokerless duplicate behavior after verifying that the addon owns the aura. The placed marker, device spell, cast destination, discovery volume and quest actors retain their original identities.

## Server verification

The expected failing baseline used the real device item and applied detection spell 34830. The player still could not detect the marker in phase 2. In the repaired fixture the same item exposed the marker to its user while a neighboring player without detection could not see it. Removing the detection aura hid the actor again. Using the device outside the volume did not grant quest progress. The canonical readback verified all marker values and the absence of the old spawn action.

## Client verification

The client still needs to confirm the direction cue, marker appearance, aura expiry and the approach to the original discovery volume. The second device uses its own destination and trigger. There is no second static marker placement in the matching TDB 735.00 archive, and the client presentation of that point remains open.
