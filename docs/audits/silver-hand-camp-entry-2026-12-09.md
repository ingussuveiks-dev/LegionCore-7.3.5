# The Silver Hand — Whispering Forest camp entrance, 2026-12-09

The user reached the Twilight camp on the outdoor map and saw no Travard.
Read-only data confirmed an active 42120 with the optional Crater portal
recorded and arrival objective 283715 still empty. The outdoor camp has no
local EventObject entry or map-1539 area-trigger teleport. The first
scenario Travard, creature 106429/spawn 361895, exists only on map 1539.
His existing arrival callback records credit 106416 after his dialogue.

The 26972 client data identifies LFGDungeons 1249 as a solo scenario for
map 1539, scenario 1092 and difficulty 12. The matching live Travard has
spawn mask 4096. Native WorldSafeLocs 5488 is the Holy outdoor safe point,
13.6 yards from the actor. The original outdoor objective marker remains
on map 0. Legion-era descriptions put the scenario intro in the abandoned
Twilight camp, followed by speaking to Travard and swimming to the Tomb.

The server now has a scoped camp trigger at the outdoor counterpart of
Travard's location. Its 25-yard radius is a reconstruction, as no original
server-side trigger volume was recovered. It admits a living solo Paladin
on active 42120 who has not claimed the weapon. It selects native scenario
1092 and transfers to 5488 through the ordinary map path. Neither the
optional Crater travel nor Holy as the current specialization is required.
The transfer gives no quest or scenario credit. Travard's actual arrival
callback and original encounter, weapon, exit and turn-in code grant their
own milestones. The event rearms after leaving its radius, and an immediate
transfer rejection clears the selector and writes a diagnostic.

- Sources are the live world and characters tables, Legion 26972 AreaTable,
  AreaTrigger, LFGDungeons and WorldSafeLocs, and the
  [Legion-era quest walkthrough](https://warcraft.blizzplanet.com/the-silver-hand/).
- The Release object and executable linked with the camp callback from
  scripts:SilverHand.obj. Native DB2 records were inspected read-only.
- Separate server startups and regression harnesses were deferred during the
  user-led client session. Entering the existing quest at the outdoor camp,
  the intro dialogue and credit, and the swim to the tomb need client
  confirmation. A repeat entry before artifact pickup follows the same
  admission rules; a player already credited for the artifact cannot reenter
  through this trigger.

A later canonical startup for the Auchindoun follow-up applied migration 43
and reached world and Battle.net readiness. The live world data confirmed
trigger 2612 at the Whispering Forest camp with the registered script. Both
servers shut down cleanly, with no new crash or error. This verified server
loading. Camp transfer, Travard's dialogue and arrival credit still need a
player in the 7.3.5 client.
