# The Brother's Trail — return to Dalaran, 2026-12-09

The client reached Krasus' Landing with 0/1 Return to Dalaran. A read-only
check of saved quest 42377 confirmed Jotun 107360, the Spark of Tyr 107378 and
Lanigosa's optional ride 108800. Objective 284746 (credit 108801, slot 11)
was still zero. This confirms the Jotun and Spark progression in the user
retest, without evidence about damage size or the pet path.

Lanigosa 107395's existing spell-click 213022 awards the optional ride and
teleports to the correct landing on map 1220. Travard 106337 at spawn 366102
is the quest ender. His original row 0 used an UPDATE event and a
20-yard player-distance action. SmartScript evaluates its source-22
condition before choosing action targets. With no invoking unit, Condition
Target 0 is Travard, who cannot satisfy the player's Spark objective, so the
action never runs.

The derived AI retains Travard's acceptance and turn-in dialogue. It
recognizes a living player with active 42377 and the saved Spark when that
player is actually visible within 20 yards at the Krasus' Landing spawn.
The normal player credit API records 108801 once and runs completion checks.
Arrival works independently of the optional ride and can acknowledge a
player who already returned. Other party members must personally meet the
same conditions. The SQL removes only the superseded timer and its filter.

- The client data lineage and encounter evidence are recorded in
  [the Jotun surrender audit](brothers-trail-jotun-2026-12-09.md).
- [The Legion-era class route](https://www.wow-pro.com/paladin-artifact-and-class-hall/)
  independently identifies Lanigosa's ride as optional and Travard as the
  Krasus' Landing turn-in.
- The Release translation unit and executable linked with Travard's LOS
  implementation from scripts:zone_dragonblight.obj. The previous user
  startup applied updates 40 and 41, reached ready, and left DBErrors.log
  unchanged and the canonical Crashes directory empty.
- The user-led retest still needs actual proximity credit and turn-in after
  the new runtime starts. Separate startup and modeled checks were deferred.
