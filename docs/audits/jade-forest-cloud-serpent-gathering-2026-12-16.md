# Arboretum gathering dailies

The server test ran the available questgiver, world loot and reward paths for each of the three pen colors. The starting state used completed egg delivery and hatching. The adult runs also used the saved growth reward. The earlier hatching and growth audits cover how a character earns those milestones.

| Quest | Required loot | Tested source | Original turn-in |
|---|---|---|---|
| 30150 Sweet as Honey | 30 Slitherscale Honey 79030 | Corpse loot from 58363 | The matching hatchling |
| 30154 The Easiest Way To A Serpent’s Heart | 5 Wildfowl Ginseng Soup 85282 | Corpse loot from 63537 | Elder Anli 58564 |
| 31708 Serpent’s Scale | 25 Serpent’s Scale 88895 | Original piles 214844 | The matching adult serpent |
| 31710 Tiny Treats | 100 88907 | Corpse loot from 65658 | The matching adult serpent |

`NativeCloudSerpentGathering.cpp` used actual creature and pet death dispatch, native corpse looting and the original pile spawns through the lock-opening spell. Repeated scale loot packets paid once. All twelve routes completed, consumed the right quantities and recorded the daily reward. The original source tables and quest routes already worked.

The test `serpents-05` exited successfully with no newly appended DB errors, server warnings, assertions or changed crash reports. Earlier test failures came from a partial fixture missing the prerequisite quest templates, unrelated Jade Forest script registrations, and an uninitialized game object lookup. Actual client visibility and daily pool rotation are separate checks.
