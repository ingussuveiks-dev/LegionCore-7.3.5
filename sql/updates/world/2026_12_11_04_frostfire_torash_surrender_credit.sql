-- Torash stops attacking during surrender before the last dialogue line.
-- Use the encounter's remembered invoker after the current victim is cleared.
UPDATE `smart_scripts`
SET `target_type` = 7
WHERE `entryorguid` = 7286400 AND `source_type` = 9 AND `id` = 6 AND `event_type` = 0
  AND `action_type` = 33 AND `action_param1` = 72864 AND `target_type` = 2;
