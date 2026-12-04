# LegionBot casting position, 2026-12-04

## Baseline

In the 14:43 Emerald Nightmare pull, the five healers logged 163 movement-related refusals on healing spells before the first deaths. Against Nythendra, Shadow and Elemental logged 88 and 70 movement refusals. Nearly all of those ranged refusals were at coordinates already sampled at least one second earlier. The trace did not record movement flags. Source review found that the bot started movement towards targets already in range and that the turn-in-place spline in the casting path set `MOVEMENTFLAG_FORWARD` before the native spell check.

## Change

- Healers stop LegionBot formation movement or chase when they need to heal or are already casting. They avoid routine formation adjustments in combat within 30 yards and line of sight of their owner. The existing healing approach still seeks a walkable position when a healing target is out of range or out of sight.
- Ranged bots stop chasing in casting range and line of sight. They hold position through casts and channels, and can approach again when the target moves away or behind an obstacle. A four-yard buffer prevents immediate re-chase on the edge of the preferred range. Auto-repeat does not pin the ranged bot to its position.
- Bot casting keeps the facing packet and drops the forward movement flag only on a newly launched turn-in-place spline. A real movement spline and the normal spell range, movement and cooldown checks retain their original semantics. The stop helper targets LegionBot formation points and chase while leaving controlled movement in the core's hands.

## Release and live verification

Compiled the production script object and linked it into the canonical Release after both servers stopped. The final map resolves `LegionBot_OnPlayerUpdate`, `FaceForBotCast` and `StopBotPursuit` to the new script object. The deployed EXE SHA-256 is `FA0CE32BF955E5FC88E4DC5812E184116CEDDB9D51E08445CE5F9784D3450ADC`. The deployment preserved the current game library and earlier Nythendra and Mistweaver fixes.

The before-run log lengths, crash inventory and rollback hashes are recorded under `.codex/legion-bot-cast-position-2026-12-04/`. No independent gameplay or modeled test was run during the user-led flow. The live comparison is pending. Recheck healing as the owner moves within range, ranged casts as the enemy moves within range, and reacquisition of range or line of sight using the movement refusals and `cast_position` trace events.
