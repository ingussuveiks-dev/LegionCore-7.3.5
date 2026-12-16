-- The 26972 LFG catalog uses the same scenario per faction in both modes.
-- Preserve the exact Normal queue IDs and admit the faction-based aliases.
UPDATE `scenario_data`
SET `DifficultyID` = 0
WHERE `MapID` = 1099 AND `DifficultyID` = 12 AND `Class` = 0
  AND ((`ScenarioID` = 182 AND `Team` = 469 AND `LfgDungeonID` = 655)
    OR (`ScenarioID` = 239 AND `Team` = 67 AND `LfgDungeonID` = 654));
