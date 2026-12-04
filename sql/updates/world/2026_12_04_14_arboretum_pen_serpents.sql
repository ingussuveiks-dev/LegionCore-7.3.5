-- The original daily roles share the Arboretum pen. Visibility selects the delivered colour and growth stage.
UPDATE `quest_template_addon` SET `PrevQuestID` = 30142 WHERE `ID` IN (30143, 31716) AND `PrevQuestID` = 0;
UPDATE `quest_template_addon` SET `RequiredMinRepFaction` = 1271, `RequiredMinRepValue` = 21000
WHERE `ID` = 30143 AND `RequiredMinRepFaction` = 0 AND `RequiredMinRepValue` = 0;

UPDATE `creature_template` SET `ScriptName` = 'npc_arboretum_pen_serpent'
WHERE `entry` BETWEEN 65669 AND 65674 AND `ScriptName` = '' AND `AIName` = '';

-- Legion quest POIs for 31704 and 31716 put the pen beside the hatch instructor.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES
    (400820, 65669, 870, 5785, 5931, 1542.8, -2565.6, 151.232, 0.9, 300),
    (400821, 65670, 870, 5785, 5931, 1542.8, -2565.6, 151.232, 0.9, 300),
    (400822, 65671, 870, 5785, 5931, 1542.8, -2565.6, 151.232, 0.9, 300),
    (400823, 65672, 870, 5785, 5931, 1542.8, -2565.6, 151.232, 0.9, 300),
    (400824, 65673, 870, 5785, 5931, 1542.8, -2565.6, 151.232, 0.9, 300)
ON DUPLICATE KEY UPDATE `guid` = `guid`;

UPDATE `creature` SET `position_x` = 1542.8, `position_y` = -2565.6, `position_z` = 151.232, `orientation` = 0.9
WHERE map = 870 AND areaId = 5931
    AND ((guid = 261578 AND id = 65674) OR (guid BETWEEN 400820 AND 400824 AND id BETWEEN 65669 AND 65673 AND guid = 400820 + (id - 65669)));
