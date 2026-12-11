# The Silver Hand Mordoth handoffs

## Reported warning

The production server emitted the finale discovery warning approximately once per second after the ritual completed, including while the reported instance had zero online players. The old callback requeued itself when its player list was empty and looked up Travard and Mordoth only through a player's local visibility. The client screenshot confirms that at least one ritual Mordoth was present earlier at 55%. It does not show whether he remained alive or loaded at the transition.

## Separate prison and ritual actors

The live database places Mordoth 106719/362044 in phase 7001 for Aid to the Fallen. That stage's static Mordoth can now engage the actual prison Travard when both are alive, in range and line of sight, and the enemy's ordinary attack checks pass. The original immunity flags and rescue criteria are unchanged. The ritual's final Mordoth is a different actor summoned by phase-7003 Travard 106777/362048. At instance creation the creature exposes its actual summon owner GUID. The finale records and resolves that exact ritual Mordoth, along with the exact ritual Travard, independently of the player's proximity search. The [Legion walkthrough](https://www.wowhead.com/quest=42120/the-silver-hand) describes Travard holding off the prison Mordoth while the player rescues the fallen, and the later Mordoth appearing during Ritual Defense.

The finale requires a contactable participant on the active quest. It delivers Travard's line once and tries original spell 215260 on the registered living ritual Mordoth. An actual death of that actor ends the cast obligation without replacing him or granting any progress. Missing or rejected actors retry at one-second intervals while the player is present, with a named diagnostic on the first and final attempts. The retry window can reopen on a participant's arrival, actual actor availability or the tracked boss's death. A world without a participant consumes no attempts. No fake boss, aura success, artifact grant or scenario credit is added.

Party frames, the prison exchange and the full 100%-to-pickup transition still need client observation. The old warning log was retained. The active gameplay workflow deferred standalone native, regression and startup tests.

Release compilation and linking passed with the replacement instance object and the three roster-related game objects. The initial combined executable for the ritual-party and Mordoth repairs had SHA-256 `BC13A37FE01A34EF1ED0C6C2D1127DBECBB7F40066CB37D054917796492B6BE5`.
