-- Stage three starts after the Horde breach of the wall.
UPDATE `quest_template_addon`
SET `PrevQuestID` = 32276
WHERE `ID` IN (32523, 32524) AND `PrevQuestID` = 0;

UPDATE `creature_template` SET `ScriptName` = 'npc_isle_elsia_breadcrumbs'
WHERE `entry` = 67985 AND `ScriptName` = '';

-- One location for each of the two breadcrumb quest markers on map 1064.
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
 `orientation`, `spawntimesecs`)
VALUES
(19616939, 67985, 1064, 6507, 6586, 7028.7, 5704.58, 32.037, 4.38, 180),
(19616940, 67985, 1064, 6507, 6587, 6776, 5424, 31.009, 1.22, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
