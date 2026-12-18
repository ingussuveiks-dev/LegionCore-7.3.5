UPDATE `creature_template` SET `ScriptName` = 'npc_cragplume_thisalee'
WHERE `entry` = 78187 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_cragplume_choluna'
WHERE `entry` = 78240 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_cragplume_landing'
WHERE `entry` IN (78251, 89179, 74125) AND `ScriptName` = '';

-- Skysea Ridge departure and Cragplume Cauldron landing from the Legion route.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
                        `orientation`, `npcflag`, `spawntimesecs`) VALUES
  (19616925, 78240, 1116, 6721, 7414, 7562.49, 1804.54, 79.67, 3.65, 1, 180),
  (19616926, 78251, 1116, 6721, 7489, 6547.71, 631.759, 242.27, 3.7, 3, 180),
  (19616927, 89179, 1116, 6721, 7489, 6541.71, 631.759, 241.72, 0.6, 3, 180),
  (19616928, 74125, 1116, 6721, 7489, 6544.71, 628.759, 242.02, 1.6, 3, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

-- Landing companions retain their original quest relations after 34337 is paid.
UPDATE `quest_template_addon` SET `PrevQuestID` = 34337
WHERE `ID` IN (34338, 34339, 34340) AND `PrevQuestID` = 0;
