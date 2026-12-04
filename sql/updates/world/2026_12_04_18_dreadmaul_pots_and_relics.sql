-- Restore Okrilla beside the 26972 quest markers at the present-day Dreadmaul outpost.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (400825, 76609, 0, 4, 4, 2, -11360, -2978, -0.587258, 3.2, 300)
ON DUPLICATE KEY UPDATE `guid` = `guid`;

UPDATE creature SET position_z = -0.587258 WHERE guid = 400825 AND id = 76609 AND map = 0 AND position_x = -11360 AND position_y = -2978;

-- The three quest-only original objects belong beside the present-day named corpses.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
SELECT pose.`guid`, pose.`entry`, c.`map`, c.`zoneId`, c.`areaId`, c.`phaseMask`,
       c.`position_x` - 0.6, c.`position_y`, c.`position_z`, c.`orientation`, SIN(c.`orientation` / 2), COS(c.`orientation` / 2), 60, 255, 1
FROM (
    SELECT 400826 AS `guid`, 233224 AS `entry`, 255082 AS `corpse`
    UNION ALL SELECT 400827, 233227, 255056
    UNION ALL SELECT 400828, 233228, 255107
) AS pose JOIN `creature` AS c ON c.`guid` = pose.`corpse` AND c.`map` = 0 AND c.`phaseMask` = 2
ON DUPLICATE KEY UPDATE `guid` = `gameobject`.`guid`;

UPDATE `quest_template_addon` SET `PrevQuestID` = 36292 WHERE `ID` = 35761 AND `PrevQuestID` = 0;
UPDATE `quest_template_addon` SET `PrevQuestID` = 35761 WHERE `ID` = 35764 AND `PrevQuestID` = 0;
