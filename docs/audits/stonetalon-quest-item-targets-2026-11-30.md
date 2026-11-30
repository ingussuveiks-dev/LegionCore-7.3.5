# Grimtotem Supremacy and Reinforcements... item admission

The Legion catalog pairs Alliance Weapon Crate 56069 with spell 77526 and Subjugator Devo's Whip 56794 with spell 78315. The original native cast check admitted a stale copy before its quest was accepted and also admitted an unrelated creature with the same faction reaction. The isolated baseline reproduced both paths for both items.

The cast now uses the existing accepted-quest item receipt and requires the actual item in carried inventory. The crate requires a living placed Stonetalon Grimtotem Ruffian, Mercenary or Sorcerer. The whip requires a living placed Stonetalon Boulderslide Rock Keeper, Geomancer or Stonepounder. The selected target continues into the existing SmartAI equipment, dialogue and rescue routes.

- `Test-QuestObjectLootNative.ps1 -StonetalonItemTargets` confirms the native cast check rejects the unrelated target and the stale item, accepts the original placed target after normal questgiver acceptance, and removes the temporary item on abandonment. The adjacent six-relic regression also passed.
- The isolated tests and canonical startup and shutdown reported no new crashes, DBErrors, warnings, errors or assertions. The final map links the rebuilt `Spell.obj` from the Release game library. The deployed worldserver SHA-256 is `4F2CC67828B8CE8D108AB05DAA8BC88C4BB223D1D69FCA046CFD215D600BB237`. Evidence is archived under `build-extractors/bin/Release/fixed/2026-11-30-stonetalon-quest-item-targets/`.
- The isolated admission check leaves the full 12-arm and six-capture sequences, repeat behavior and final turn-ins open. Barrier to Entry (25999) uses a separate native cast and three effects. Its live mine placement and credit sequence still need a full regression.
