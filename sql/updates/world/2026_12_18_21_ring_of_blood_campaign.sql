-- Exactly one version of the letter is available, based on the two arena finishes.
UPDATE `quest_template_addon`
SET `ExclusiveGroup` = 36219
WHERE `ID` IN (36219, 36280, 36281, 36282) AND `ExclusiveGroup` = 0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
 `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`,
 `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(19, 0, 36219, 0, 0, 8, 0, 34666, 0, 0, 1, 0, '', 'Ring of Blood letter: Ring of Trials unfinished'),
(19, 0, 36219, 0, 0, 8, 0, 36566, 0, 0, 1, 0, '', 'Ring of Blood letter: Stonemaul Arena unfinished'),
(19, 0, 36280, 0, 0, 8, 0, 34666, 0, 0, 0, 0, '', 'Ring of Blood letter: Ring of Trials finished'),
(19, 0, 36280, 0, 0, 8, 0, 36566, 0, 0, 1, 0, '', 'Ring of Blood letter: Stonemaul Arena unfinished'),
(19, 0, 36281, 0, 0, 8, 0, 34666, 0, 0, 1, 0, '', 'Ring of Blood letter: Ring of Trials unfinished'),
(19, 0, 36281, 0, 0, 8, 0, 36566, 0, 0, 0, 0, '', 'Ring of Blood letter: Stonemaul Arena finished'),
(19, 0, 36282, 0, 0, 8, 0, 34666, 0, 0, 0, 0, '', 'Ring of Blood letter: Ring of Trials finished'),
(19, 0, 36282, 0, 0, 8, 0, 36566, 0, 0, 0, 0, '', 'Ring of Blood letter: Stonemaul Arena finished');

-- The original Frostwall level 3 notice is retained. Place the letter at the town hall
-- in both campaign-enabled tiers of Lunarfall and at Frostwall level 2.
INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `position_x`, `position_y`, `position_z`,
 `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
VALUES
(19616935, 234243, 1153, 7004, 7103, 2, 5592.8, 4579.4, 138.1, 5.94, 0.17075, -0.98529, 180, 255, 1),
(19616936, 234243, 1330, 7004, 7210, 2, 5592.8, 4579.4, 138.22, 5.94, 0.17075, -0.98529, 180, 255, 1),
(19616937, 234243, 1159, 7078, 7086, 2, 1932.87, 299.458, 91.8575, 3.70276, 0.96089, -0.27692, 180, 255, 1)
ON DUPLICATE KEY UPDATE `guid` = `gameobject`.`guid`;

-- Gurgthock meets the player on the gold pile in his stash, by the shared Legion POI.
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
 `orientation`, `spawntimesecs`)
VALUES
(19616935, 84637, 1116, 6755, 7368, 3558.15, 5736.02, 47.15, 0.6, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
