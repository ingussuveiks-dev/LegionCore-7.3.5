-- Forging the Soul Trap uses spell focus 1829 at the original 33114 forge POI.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
    `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`,
    `rotation3`, `spawntimesecs`, `animprogress`, `state`)
VALUES (400832, 223080, 1116, 6719, 6857, 1, 1, 1393, 1001, 130.436, 0, 0, 0, 0, 1, 180, 255, 1)
ON DUPLICATE KEY UPDATE `guid` = `guid`;

-- The expendable quest bundle must only be forged during its own accepted quest.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceGroup` = 0 AND `SourceEntry` = 147002
    AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 9 AND `ConditionTarget` = 0
    AND `ConditionValue1` = 33114;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
    `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (17, 0, 147002, 0, 0, 9, 0, 33114, 0, 0, 0, 0, '', 'Forge the Soul Trap only during quest 33114');
