-- The Cataclysm route starts at Tonga and follows the original exploration volume.
UPDATE `quest_template_addon` AS `retired`
INNER JOIN `disables` AS `disabled`
    ON `disabled`.`sourceType` = 1 AND `disabled`.`entry` = `retired`.`ID`
INNER JOIN `quest_template_addon` AS `offer`
    ON `offer`.`ID` = `retired`.`NextQuestID` AND `offer`.`PrevQuestID` = 0
SET `retired`.`NextQuestID` = 0
WHERE `retired`.`ID` = 886 AND `retired`.`NextQuestID` = 870;

UPDATE `areatrigger_scripts` SET `ScriptName` = 'at_quest_arrival'
WHERE `entry` = 216 AND `ScriptName` = 'SmartTrigger';

DELETE FROM `smart_scripts`
WHERE `entryorguid` = 216 AND `source_type` = 2 AND `id` = 0 AND `link` = 0
    AND `event_type` = 46 AND `event_param1` = 216 AND `action_type` = 15 AND `action_param1` = 870 AND `target_type` = 7
    AND EXISTS (SELECT 1 FROM `areatrigger_scripts` WHERE `entry` = 216 AND `ScriptName` = 'at_quest_arrival');
