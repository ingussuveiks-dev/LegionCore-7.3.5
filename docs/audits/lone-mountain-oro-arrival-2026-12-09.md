# The Lone Mountain — Warbrave Oro arrival, 2026-12-09

The server logged three calls to the deprecated quest event API at 15:51:22–24.
The live SmartAI row 97666/0/3 fired whenever a friendly unit stayed within
15 yards and line of sight. Its alive condition admitted players even after
the event had marked their active quest complete. Action 15 marked the quest
complete through the legacy API, then linked row 4 gave shared creature
credit 97377. The same credit entry appears in seven quest objective records.

The new Oro AI records native objective 279996 only for a living player with
incomplete 39733 at Dalaran spawn 340576, with the original 15-yard range and
line of sight. The two other Oro 97666 spawns are in Highmountain. The original
quest description and Legion-era route place the turn-in at Krasus' Landing.
The arrival records the counter first and then satisfies the existing
exploration requirement through the ordinary quest completion and client
notification APIs. The original optional/hidden flags (28), the legacy event
requirement in the quest definition, the Oro turn-in and his SmartAI flight
offer for 38907 remain. This arrival cannot grant the shared credit to
unrelated quests or grouped players. Saved complete quests remain eligible
for the normal turn-in.

- Evidence from build 25549 and native records is in
  [the Highmountain introduction audit](highmountain-intro-2026-10-10.md).
- Dalaran location and turn-in are documented in the
  [Legion-era Alliance route](https://warcraft.blizzplanet.com/the-lone-mountain-highmountain-quests-alliance/)
  and [Legion-era neutral route](https://www.wow-pro.com/highmountain-neutral/).
- The Release translation unit and executable linked with the Oro
  implementation from scripts:highmountain_intro.obj. The live world data
  and old server log were inspected read-only. Separate startup and modeled
  tests were deferred during the user-led client session.
- Client verification still needs a fresh 39733 at the Dalaran Oro, 39733
  turn-in and 38907 offer. A return visit should leave the completed quest
  alone and add no deprecated-event error.
