-- The two factions use the same three sites in the present-day Nethergarde.
START TRANSACTION;

INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
    `position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,
    `spawntimesecs`,`animprogress`,`AiID`,`state`,`isActive`,`personal_size`)
SELECT sites.`guid`, sites.`entry`, h.`map`, h.`zoneId`, h.`areaId`, h.`spawnMask`, h.`phaseMask`, h.`PhaseId`,
       h.`position_x`, h.`position_y`, h.`position_z`, h.`orientation`, h.`rotation0`, h.`rotation1`, h.`rotation2`, h.`rotation3`,
       h.`spawntimesecs`, h.`animprogress`, h.`AiID`, h.`state`, h.`isActive`, h.`personal_size`
FROM (SELECT 25191501 AS `guid`, 232526 AS `entry`, 25173914 AS `source`, 233201 AS `horde`
      UNION ALL SELECT 25191502, 232531, 25173912, 233202
      UNION ALL SELECT 25191503, 232532, 25173913, 233203) AS sites
JOIN `gameobject` AS h ON h.`guid` = sites.`source` AND h.`id` = sites.`horde`
    AND h.`map` = 0 AND h.`zoneId` = 4 AND h.`areaId` = 1438 AND h.`phaseMask` = 2
WHERE NOT EXISTS (SELECT 1 FROM `gameobject` AS a WHERE a.`id` = sites.`entry` AND a.`map` = 0 AND a.`areaId` = 1438);

UPDATE `gameobject_template`
SET `Data1` = CASE WHEN `entry` IN (232526, 232531, 232532) THEN 35492 ELSE 35751 END,
    `Data3` = 3000, `flags` = `flags` | 32, `ScriptName` = 'go_nethergarde_claim_flag'
WHERE `entry` IN (232526, 232531, 232532, 233201, 233202, 233203) AND `type` = 10 AND `Data0` = 1690;

COMMIT;
