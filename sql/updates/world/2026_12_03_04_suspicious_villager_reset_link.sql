-- Suspicious Villager: RESET sets the 1 HP floor. HEALTH_PCT then runs
-- independently in combat and starts the surrender actions at 0–1% HP.
UPDATE `smart_scripts`
SET `link` = 0
WHERE `entryorguid` = 120144
  AND `source_type` = 0
  AND `id` = 1
  AND `event_type` = 25
  AND `action_type` = 42
  AND `action_param1` = 1
  AND `action_param2` = 0
  AND `link` = 2;
