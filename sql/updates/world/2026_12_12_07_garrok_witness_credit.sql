START TRANSACTION;

SET @garrok_orig := (
    SELECT COUNT(*) = 14
       AND EXISTS (SELECT 1 FROM creature_template WHERE entry = 80547 AND AIName = 'SmartAI' AND ScriptName = '')
       AND MIN(id) = 0 AND MAX(id) = 13
       AND SUM(id = 2 AND action_type = 1 AND action_param1 = 1 AND event_param1 = 8000 AND event_param2 = 8000) = 1
       AND SUM(id = 3 AND action_type = 85 AND action_param1 = 162650) = 1
    FROM smart_scripts
    WHERE entryorguid = 8054700 AND source_type = 9
);

UPDATE smart_scripts SET id = id + 1
WHERE @garrok_orig = 1 AND entryorguid = 8054700 AND source_type = 9 AND id BETWEEN 3 AND 13
ORDER BY id DESC;

INSERT INTO smart_scripts (
    entryorguid, source_type, id, Difficulties,
    event_type, event_chance, action_type, action_param1, action_param2, target_type, comment
)
SELECT 8054700, 9, 3, '', 0, 100, 45, 7, 1, 1,
    'Gar''rok - On second farewell line - Signal the witnessed farewell'
WHERE @garrok_orig = 1;

UPDATE creature_template
SET ScriptName = 'npc_wod_garrok_farewell'
WHERE @garrok_orig = 1 AND entry = 80547 AND AIName = 'SmartAI' AND ScriptName = '';

COMMIT;
