# Withered Outcasts at Azurewing Repose

The player reported a crowd of Withered Outcasts appearing to respawn immediately during the Azurewing Repose quest route. Template 91157 has 63 Azurewing Repose spawns and 16 distinct positions. Forty-eight spawns share the exact position 668.163, 6622.92, 60.3011, the same phases and stationary movement. All 63 have a 300-second respawn interval. The stack is already present in the project's original 7.3.5 world dump. The local TDB reference had no spawn records for this actor.

The live read-only review found no spawn-specific addon, pool, formation, linked respawn, event, waypoint or SmartAI reference for the stack. World29 keeps the original lowest-GUID spawn at the shared position and preserves the other 15 positions, phase visibility, loot and five-minute respawn interval. Quest 38014 still has 16 distinct eligible spawn positions for its 15 kills. The exact-match guard matched the live data. All 48 affected world rows were exported before publication and hashed locally under `.codex/azurewing-outcast-spawns-20261130`.

The live user's game client provided the baseline observation. Source and data review did not include a separate native or agent-owned server test. The next startup and client visit can verify that only one Outcast appears at the shared position.
