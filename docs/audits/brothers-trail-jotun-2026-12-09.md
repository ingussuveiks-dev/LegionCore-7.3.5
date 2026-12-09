# The Brother's Trail — Jotun surrender, 2026-12-09

The client showed a dead Jotun in Dragonblight and 0/1 Defeat Jotun for
quest 42377. The saved quest had the Galford milestone and no Jotun credit.
Jotun 107361 has no native death alias for objective 284168, which counts
credit entry 107360.

The live Lanigosa 107359 gossip runs 213018 and event 51151 summons a private
Jotun. SmartAI event 1 requires a live, fighting Jotun at 0–40% health. It
runs once and preserves the existing faction change and conversation 2267.
Its invoker casts 213020 after 200 ms. Legion 7.3.5 SpellEffect gives 107360
through effect 90. The same chain spawns the Spark of the Fallen Exarch.
A lethal hit could pass through the threshold before the AI evaluated it.

The derived AI retains the original SmartAI and bounds combat damage after
level scaling, in the same relative health units used by DealDamage. The
private encounter accepts damage from the summoning player and their
pet/guardian. The original quest attempt and its Galford milestone admit the
encounter. Abandonment, failed admission on a replacement attempt, loss of the
owner or leaving the fight cannot credit a stale summon. The surrender spell
still awards the real objective.

Source and live read-only world data were reviewed and the affected Release
translation unit and final worldserver linked. The final map resolves the
registration from scripts:zone_dragonblight.obj. The ongoing user-led client
test deferred separate startup, native and modeled tests. The user's client
retest confirmed Jotun credit and the Spark interaction. The user later
confirmed the return to Dalaran and the Travard turn-in after the follow-up
repair. The size of the hit that triggered surrender, pet final blows and
re-entry remain unverified. See the [Dalaran return audit](brothers-trail-dalaran-return-2026-12-09.md).
