# Meatgut Needs Bones

Meatgut's original level-98 turn-in uses quest 35928, carried item 113578 and a stack of 20. The original data blocked subsequent turn-ins after the first reward. Period accounts describe multiple turn-ins at the same NPC. The migration restores the repeatable flag and preserves the original objective, quest type, rewards and all 17 ordinary loot sources. [Meatgut source](https://www.wowhead.com/ptr/npc%3D82727/meatgut)

`Test-QuestObjectLootNative.ps1 -Meatgut` loaded the actual quest addon and ran the native reward packet at the original NPC for Alliance and Horde at level 110. Each player received one gold reward per stack and was denied at 19 and at zero bones. The original-data counterfactual blocked the second stack with all 20 bones carried. The first repaired probe used a partial quest fixture that omitted the addon flags. After loading the addon through the native method, both counterfactual and repaired probes had clean diagnostics. The bags held controlled stacks for the boundary checks. Actual field loot and the client's reward form remain separate checks.

The live updater recorded migration SHA-1 `604780AF9C768949AB04049FC16ECDABFD6D7077`. The live readback confirmed repeatability and all 17 non-quest-only loot rows. Both canonical servers reached readiness and exited gracefully with code 0. No new crashes, appended DB errors or unexplained diagnostic lines appeared.

Archived 78 files in `build-extractors/bin/Release/fixed/2026-12-09-meatgut/`. Archive manifest SHA-256 `AC241E029BAC9FB1375FB14592C3421BCCA37C7102B2EE363FA5431823C595B3`. Removed 20 regenerable test files totaling 1,461,620,318 bytes. Removal manifest SHA-256 `27939CCE28744C6867EAC83904761C021D0375D21D555C73FE7A2C096085B26A`.
