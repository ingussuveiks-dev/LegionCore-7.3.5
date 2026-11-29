-- After the deal credit, the selecting player uses native Break Manacles.
START TRANSACTION;
SET @baron_scope := (
    EXISTS (SELECT 1 FROM `quest_objectives` WHERE `ID`=254392 AND `QuestID`=14046 AND `ObjectID`=34769 AND `Amount`=1)
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=3467 AND `source_type`=0 AND `id`=3 AND `link`=4 AND `event_type`=61 AND `action_type`=15 AND `action_param1`=14046 AND `target_type`=7)
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id`=66176)
);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 66176,'spell_q14046_break_manacles' WHERE @baron_scope;
UPDATE `smart_scripts` SET `action_type`=85,`action_param1`=66176,`action_param2`=2,`target_type`=1,`comment`='Link - selecting player breaks the Baron manacles'
WHERE @baron_scope AND `entryorguid`=3467 AND `source_type`=0 AND `id`=3 AND `link`=4;
COMMIT;
