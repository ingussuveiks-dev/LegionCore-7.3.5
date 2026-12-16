-- The surrender credit must hit the player even if they are still casting
-- the attack that forced Sigurd to yield.
UPDATE `smart_scripts`
SET `action_param2` = 2
WHERE `entryorguid` = 100363 AND `source_type` = 0 AND `id` = 14 AND `link` = 18
  AND `event_type` = 61 AND `action_type` = 85 AND `action_param1` = 197830
  AND `action_param2` = 0 AND `target_type` = 7;
