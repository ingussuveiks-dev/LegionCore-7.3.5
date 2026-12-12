START TRANSACTION;

-- Start Ka'alu's original path once. Restarting it fires WAYPOINT_ENDED for
-- the interrupted path and can trigger the landing actions too early.
UPDATE `smart_scripts` SET `event_flags` = 1
WHERE `entryorguid` = 84025 AND `source_type` = 0 AND `id` = 4
  AND `event_type` = 60 AND `action_type` = 53 AND `action_param1` = 1 AND `action_param2` = 84025;

-- Run the original cleanup on arrival at the terrace instead of after 27 s.
UPDATE `smart_scripts` SET `event_type` = 58, `event_param1` = 1, `event_param2` = 84025,
  `event_param3` = 0, `event_param4` = 0
WHERE `entryorguid` = 84025 AND `source_type` = 0 AND `id` = 5
  AND `event_type` = 60 AND `action_type` = 80 AND `action_param1` = 8402500;

-- The native eject spell can use its caster's vehicle kit. Eject passengers
-- from Ka'alu, even if the original rider has already left the seat.
UPDATE `smart_scripts` SET `action_type` = 11, `target_type` = 1
WHERE `entryorguid` = 8402500 AND `source_type` = 9 AND `id` = 4
  AND `action_type` = 85 AND `action_param1` = 65785 AND `target_type` = 7;

COMMIT;
