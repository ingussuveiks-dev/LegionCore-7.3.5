-- Speaker for the Dead (34789): keep the authored public ritual under one real request.
UPDATE `creature_template` SET `ScriptName`='npc_elodor_ritual_maladaar'
WHERE `entry`=88972 AND `AIName`='SmartAI' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_elodor_ritual_hataaru'
WHERE `entry`=82545 AND `AIName`='SmartAI' AND `ScriptName`='';

-- The original starts, speech, jumps, spirit summon and imp group remain in SmartAI.
-- Credit comes from the admitted owner and the genuine deaths of the summons.
DELETE FROM `smart_scripts`
WHERE `source_type`=9 AND `action_type`=33 AND `target_type`=16
  AND ((`entryorguid`=8897200 AND `id`=2 AND `action_param1`=82547)
    OR (`entryorguid`=8897203 AND `id`=0 AND `action_param1`=82548));
DELETE FROM `smart_scripts`
WHERE `entryorguid`=82543 AND `source_type`=0 AND `id`=5 AND `event_type`=6
  AND `action_type`=45 AND `action_param1`=2 AND `action_param2`=2 AND `target_param1`=88972;

-- The spirit owns the five imps. Retire it with the encounter after their death callbacks.
DELETE FROM `smart_scripts`
WHERE `entryorguid`=8254500 AND `source_type`=9 AND `id`=12 AND `action_type`=41 AND `target_type`=1;
