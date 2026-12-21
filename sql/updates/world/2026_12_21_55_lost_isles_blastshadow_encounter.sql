START TRANSACTION;

UPDATE creature_template
SET AIName = '', ScriptName = 'npc_lost_isles_blastshadow_encounter'
WHERE entry IN (39194, 39195) AND AIName = 'SmartAI' AND ScriptName = '';

INSERT INTO creature_text (CreatureID, GroupID, ID, Text, Type, Language, Probability, BroadcastTextID, comment)
SELECT 39195, 0, 0, 'Kill that goblin, quickly!', 12, 0, 100, 39341, 'Delicia Whipsnaps - Aggro'
WHERE NOT EXISTS (SELECT 1 FROM creature_text WHERE CreatureID = 39195 AND GroupID = 0 AND ID = 0);

INSERT INTO creature_text (CreatureID, GroupID, ID, Text, Type, Language, Probability, BroadcastTextID, comment)
SELECT 39195, 1, 0, 'NOOOOOOO!', 14, 0, 100, 39297, 'Delicia Whipsnaps - Death'
WHERE NOT EXISTS (SELECT 1 FROM creature_text WHERE CreatureID = 39195 AND GroupID = 1 AND ID = 0);

INSERT INTO smart_scripts
    (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
     action_type, action_param1, target_type, comment)
SELECT 39195, 0, 1, 0, 4, 0, 100, 0, 1, 0, 1, 'Delicia Whipsnaps - On Aggro - Say'
WHERE NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid = 39195 AND source_type = 0 AND id = 1);

INSERT INTO smart_scripts
    (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
     action_type, action_param1, target_type, comment)
SELECT 39195, 0, 2, 0, 6, 0, 100, 0, 1, 1, 1, 'Delicia Whipsnaps - On Death - Yell'
WHERE NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid = 39195 AND source_type = 0 AND id = 2);

COMMIT;
