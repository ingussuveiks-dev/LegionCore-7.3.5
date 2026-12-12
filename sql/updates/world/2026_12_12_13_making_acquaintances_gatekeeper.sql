START TRANSACTION;

-- Khadgar's final DATA 1/1 already plays the Gatekeeper's returning animation.
-- Use that signal to schedule the reply outside Khadgar's running action list.
UPDATE `smart_scripts` SET `link` = 6, `event_flags` = 1
WHERE `entryorguid` = 80183 AND `source_type` = 0 AND `id` = 3
  AND `event_type` = 38 AND `event_param1` = 1 AND `event_param2` = 1 AND `action_type` = 128;

UPDATE `smart_scripts` SET `event_type` = 59, `event_param1` = 1, `event_param2` = 0
WHERE `entryorguid` = 80183 AND `source_type` = 0 AND `id` = 4
  AND `event_type` = 60 AND `action_type` = 45 AND `target_type` = 19 AND `target_param1` = 80182;

INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`,
  `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`,
  `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `comment`)
VALUES (80183, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 67, 1, 750, 750, 1,
  'Gatekeeper - After Khadgar finishes speaking - Schedule reply');

COMMIT;
