START TRANSACTION;

-- Acceptance plays group 0 for 3 seconds. Its TEXT_OVER event is dispatched by SmartAI's text timer.
UPDATE `smart_scripts` SET `link` = 0
WHERE `entryorguid` = 102018 AND `source_type` = 0 AND `id` = 3 AND `link` = 4
  AND `event_type` = 19 AND `event_param1` = 40832
  AND `action_type` = 1 AND `action_param1` = 0 AND `action_param2` = 3000;

-- TEXT_OVER expects the group first and the talking creature second.
UPDATE `smart_scripts` SET `event_param1` = 0, `event_param2` = 102018
WHERE `entryorguid` = 102018 AND `source_type` = 0 AND `id` = 4 AND `link` = 5
  AND `event_type` = 52 AND `event_param1` = 102018 AND `event_param2` = 1
  AND `action_type` = 1 AND `action_param1` = 2;

COMMIT;
