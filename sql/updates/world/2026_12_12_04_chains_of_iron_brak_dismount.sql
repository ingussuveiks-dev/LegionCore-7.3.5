START TRANSACTION;

-- Nisha must release the control-vehicle aura before Brak receives DATA 3/3.
UPDATE smart_scripts SET link=13, action_type=28, action_param1=52391, action_param2=0,
    target_type=1, target_param1=0, target_param2=0, comment='Nisha - Waypoint 5 - Release Brak before her jump'
WHERE entryorguid=82118 AND source_type=0 AND id=7 AND link=0 AND event_type=40
  AND event_param1=5 AND event_param2=82118 AND action_type=45 AND action_param1=3 AND action_param2=3
  AND target_type=19 AND target_param1=81254 AND target_param2=100;
SET @nisha_released_brak = ROW_COUNT();
INSERT INTO smart_scripts (entryorguid, source_type, id, event_type, action_type, action_param1, action_param2,
    target_type, target_param1, target_param2, comment)
SELECT 82118, 0, 13, 61, 45, 3, 3, 19, 81254, 100, 'Nisha - After releasing Brak - Send the jump signal'
FROM DUAL WHERE @nisha_released_brak=1;

COMMIT;
