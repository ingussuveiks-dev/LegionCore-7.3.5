-- The level-three Frostwall hall uses the same ground floor as the nearby
-- hall questgivers. Restore the existing Saurfang visitor template there.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (25300920,91195,1153,7004,7103,2,1,5571.15,4599.11,142.122,0.12,300);

-- Keep the existing turn-in relations and the original raid objectives/rewards.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES
(91195,37756),(91195,37757),(91195,37758),(91195,37762),(91195,37763),(91195,37764),(91195,37765),
(91195,39221),(91195,39225),(91195,39228),(91195,39231),(91195,39232),
(89763,37766),(89763,37767),(89763,37768),(89763,37769),(89763,37770),(89763,37771),(89763,37772),
(89763,39250),(89763,39253),(89763,39256),(89763,39259),(89763,39260);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 19,0,q.quest,0,0,22,0,IF(q.id=91195,1153,1159),0,0,0,0,
       'condition_draenor_raid_weekly','Draenor raid weekly - current pair in a tier-three garrison'
FROM `creature_queststarter` q
WHERE (q.id=91195 AND q.quest IN (37756,37757,37758,37762,37763,37764,37765,39221,39225,39228,39231,39232))
   OR (q.id=89763 AND q.quest IN (37766,37767,37768,37769,37770,37771,37772,39250,39253,39256,39259,39260));
