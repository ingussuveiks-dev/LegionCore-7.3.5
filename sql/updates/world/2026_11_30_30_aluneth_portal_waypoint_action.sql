-- The Azuregos waypoint must dispatch the instance GUID handoff.
-- SMART_ACTION_SET_INST_DATA64 is 35. Action 64 stores a target list.
START TRANSACTION;

SET @bilaal_portal_action_matches = EXISTS (
    SELECT 1 FROM smart_scripts
    WHERE entryorguid = 104546 AND source_type = 0 AND id = 7 AND link = 5
        AND event_type = 40 AND event_flags = 1 AND event_param1 = 1 AND event_param2 = 104546
        AND action_type IN (35, 64) AND action_param1 = 104546 AND target_type = 1
);
SET @bilaal_portal_action_check = IF(@bilaal_portal_action_matches, 'DO 0',
    'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT=''Azuregos portal waypoint action differs from the expected row''');
PREPARE bilaal_portal_action_guard FROM @bilaal_portal_action_check;
EXECUTE bilaal_portal_action_guard;
DEALLOCATE PREPARE bilaal_portal_action_guard;

UPDATE smart_scripts
SET action_type = 35
WHERE @bilaal_portal_action_matches AND entryorguid = 104546 AND source_type = 0 AND id = 7
    AND action_type = 64;

COMMIT;
