-- Restore the three missing inspection objectives and the original eastern placement.
INSERT INTO `quest_objectives` (`ID`,`QuestID`,`Type`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Flags2`,`TaskStep`,`Description`,`VerifiedBuild`,`Bugged`)
SELECT `pylon`.`objective`, `pylon`.`quest`, 2, 0, `pylon`.`entry`, 1, 0, 0, 0, `pylon`.`description`, 0, 0
FROM (
    SELECT 9024721 AS `objective`, 24721 AS `quest`, 164957 AS `entry`, 'Discover and examine the Eastern Crystal Pylon' AS `description`
    UNION ALL SELECT 9024722, 24722, 164955, 'Discover and examine the Northern Crystal Pylon'
    UNION ALL SELECT 9024723, 24723, 164956, 'Discover and examine the Western Crystal Pylon'
) AS `pylon`
INNER JOIN `quest_template` AS `q` ON `q`.`ID` = `pylon`.`quest`
WHERE NOT EXISTS (SELECT 1 FROM `quest_objectives` WHERE `QuestID` = `pylon`.`quest`);

INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,
    `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
SELECT 232125, 164957, 1, 490, 1942, 1, 1, '', -7199.53, -2321.68, -227.072, 1.64061,
    0, 0, 0.731354, 0.681998, 120, 255, 1
FROM `gameobject_template` WHERE `entry` = 164957
    AND NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `id` = 164957 AND `map` = 1);

-- Ithis' native twister uses the 7.3.5 spell destination above the eastern pylon.
INSERT INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
VALUES (72244,1,-7179.2,-2312.2,-237.318,0)
ON DUPLICATE KEY UPDATE `id` = `spell_target_position`.`id`;

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `ScriptName` = 'npc_ithis_pylon_guide'
WHERE `entry` = 38263 AND `AIName` = '' AND `ScriptName` = '' AND `gossip_menu_id` = 0;
