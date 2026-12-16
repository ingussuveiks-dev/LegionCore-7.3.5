-- Restore the Frostfire story camp at the matching bonfire in tier-three Frostwall.
INSERT INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`,
     `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
SELECT CASE `id` WHEN 74163 THEN 146980575 WHEN 74808 THEN 146980576 WHEN 88649 THEN 146980577 END,
    `id`, 1153, 7004, 7103, `spawnMask`, `phaseMask`, `PhaseId`,
    `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`
FROM `creature` AS source
WHERE source.`map` = 1330
  AND ((source.`guid` = 347888 AND source.`id` = 74163)
    OR (source.`guid` = 347897 AND source.`id` = 74808)
    OR (source.`guid` = 347902 AND source.`id` = 88649))
  AND NOT EXISTS (SELECT 1 FROM `creature` AS resident WHERE resident.`map` = 1153 AND resident.`id` = source.`id`);

-- Returning to Durotan on tier three must not open the tier-two invasion.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`,
     `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 19, 0, 37291, 0, 0, 22, 0, 1153, 0, 0, 1, 0, '', 'Thunderlord Invasion! is unavailable in tier-three Frostwall'
WHERE NOT EXISTS (
    SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceGroup` = 0 AND `SourceEntry` = 37291
      AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 22 AND `ConditionTarget` = 0
      AND `ConditionValue1` = 1153 AND `ConditionValue2` = 0 AND `ConditionValue3` = 0 AND `NegativeCondition` = 1);
