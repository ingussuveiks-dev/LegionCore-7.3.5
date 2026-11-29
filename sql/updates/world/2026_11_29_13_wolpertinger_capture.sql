-- The creature is consumed after 41622 actually stores item 32906.
START TRANSACTION;
SET @wolpertinger_scope := (
    (SELECT COUNT(*) FROM `quest_objectives` WHERE `QuestID` IN (11117,11431) AND `Type`=1 AND `ObjectID`=32906 AND `Amount`=5)=2
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=23487 AND `source_type`=0 AND `id`=0 AND `link`=1 AND `event_type`=8 AND `event_param1`=41621 AND `action_type`=11 AND `action_param1`=41622)
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=23487 AND `source_type`=0 AND `id`=1 AND `link`=0 AND `event_type`=61 AND `action_type`=41)
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id`=41621)
);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 41621,'spell_wolpertinger_net_capture' WHERE @wolpertinger_scope;
DELETE FROM `smart_scripts` WHERE @wolpertinger_scope AND `entryorguid`=23487 AND `source_type`=0 AND `id` IN (0,1);
UPDATE `creature_template` SET `AIName`=''
WHERE @wolpertinger_scope AND `entry`=23487 AND `AIName`='SmartAI' AND `ScriptName`='' AND
    NOT EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=23487 AND `source_type`=0);
COMMIT;
