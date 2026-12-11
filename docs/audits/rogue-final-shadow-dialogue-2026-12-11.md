# The Final Shadow chair dialogue

During the Rogue initiation quest 40839, the player saw Valeera's opening line and Lord Jorach's following line twice after using the chair. The live seat is goober 246670, spawn 110658 on map 1220. Its single SmartAI gossip action casts 202417, which opens conversation 1192. The same chair's native use spell 210001 seats the player and grants 102498. The original conversation record has separate line IDs rather than paired copies of the opening lines.

The GameObjectUse handler reaches `GossipHello` through `GossipUse`, while GameObjReportUse calls `GossipHello` directly. Both paths used to run event 64 on this chair. The AI now admits that event through the actual use path for this one spawn. Its native seating spell, quest conditions, conversation timing, helper 105949 and induction credit 102502 still use their original paths. The original run reached the quest reward despite the duplicated dialogue.

Release compiled `SmartAI.cpp`. The final linker response selected the archive containing the replacement object and the canonical scripts archive. The staged worldserver SHA-256 is `B0C74230098C7EE0D7ADE688165B6343BF0DF4020D74A608FD99123AA78A708A`. The duplicate-dialogue fix is pending deployment and client replay. No separate automated or agent-owned gameplay check ran during the user's Rogue playthrough.

Passive diagnostics found no crash report. The live DBErrors log contains separate link issues for the Ravenholdt Courier 102018 and event object 502. The chair's event has no linked row. Those diagnostics remain available for independent investigation.
