-- Restore the original projection at the shared Gul'var quest turn-in marker.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (400831, 77417, 1116, 6719, 6797, 1, 1385, 991, 131.79, 3.14, 180)
ON DUPLICATE KEY UPDATE `guid` = `guid`;

-- The projection only asks for Krosnis's heart after receiving the three shards.
UPDATE `quest_template_addon` SET `PrevQuestID` = 33066 WHERE `ID` = 33168 AND `PrevQuestID` = 0;
