START TRANSACTION;

UPDATE `creature_template` SET AIName = '', ScriptName = 'npc_highbank_parting_package'
WHERE entry = 49384 AND AIName = 'SmartAI' AND ScriptName = '';

DELETE s FROM `smart_scripts` s
JOIN `creature_template` c ON c.entry = s.entryorguid AND c.ScriptName = 'npc_highbank_parting_package'
WHERE s.entryorguid = 49384 AND s.source_type = 0 AND s.link = 0 AND s.event_type = 60
  AND s.action_type = 33 AND s.target_type = 18 AND s.target_param1 = 10
  AND ((s.id = 0 AND s.action_param1 = 49381) OR (s.id = 1 AND s.action_param1 = 49380) OR (s.id = 2 AND s.action_param1 = 49144));

DELETE s FROM `conditions` s
JOIN `creature_template` c ON c.entry = s.SourceEntry AND c.ScriptName = 'npc_highbank_parting_package'
WHERE s.SourceTypeOrReferenceId = 22 AND s.SourceEntry = 49384 AND s.SourceId = 0 AND s.ElseGroup = 0
  AND s.ConditionTypeOrReference = 30 AND s.ConditionTarget = 0 AND s.ConditionValue2 = 10
  AND ((s.SourceGroup = 1 AND s.ConditionValue1 = 301320) OR (s.SourceGroup = 2 AND s.ConditionValue1 = 301321)
      OR (s.SourceGroup = 3 AND s.ConditionValue1 = 301322));

INSERT INTO `spell_script_names` (spell_id, ScriptName)
SELECT 91976, 'spell_highbank_plant_parting_package'
FROM `creature_template` c
WHERE c.entry = 49384 AND c.ScriptName = 'npc_highbank_parting_package'
  AND NOT EXISTS (SELECT 1 FROM `spell_script_names` s WHERE s.spell_id = 91976 AND s.ScriptName = 'spell_highbank_plant_parting_package');

COMMIT;
