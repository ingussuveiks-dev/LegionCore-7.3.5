-- Restore the Stonescar Gorge school at Legion's objective pin and the local river surface.
INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7541,409,0,'5609',0,'Huge Stormrays - Stonescar Gorge school');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (23,7541,409,0,0,9,0,41275,0,0,0,0,'','Huge Stormrays - accepted quest'),
       (23,7541,409,0,0,60,0,41275,0,0,0,0,'','Huge Stormrays - running rotation');

UPDATE `gameobject_template` pool
JOIN `gameobject_loot_template` fish ON fish.`Entry`=pool.`entry` AND fish.`Item`=134571 AND fish.`Reference`=0 AND fish.`Currency`=0
LEFT JOIN `gameobject_loot_template` former ON former.`Entry`=65098
SET pool.`Data1`=pool.`entry`, fish.`QuestRequired`=1
WHERE pool.`entry`=247587 AND pool.`type`=25 AND former.`Entry` IS NULL
  AND (pool.`Data1`=65098 OR (pool.`Data1`=pool.`entry` AND fish.`QuestRequired`=0));

INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,
 `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
SELECT 25300001,pool.`entry`,poi.`MapID`,rotation.`QuestSortID`,8337,1,1,phase.`phaseId`,point.`X`,point.`Y`,142.458,0,
       0,0,0,1,300,255,1
FROM `gameobject_template` pool
JOIN `quest_template` rotation ON rotation.`ID`=41275 AND rotation.`QuestSortID`=7541
JOIN `world_quest_update` schedule ON schedule.`QuestID`=rotation.`ID` AND schedule.`VariableID`=10941 AND schedule.`AreaID`='8337'
JOIN `quest_poi` poi ON poi.`QuestID`=rotation.`ID` AND poi.`QuestObjectiveID`=282155 AND poi.`MapID`=1220
JOIN `quest_poi_points` point ON point.`QuestID`=poi.`QuestID` AND point.`Idx1`=poi.`Idx1` AND point.`X`=2780 AND point.`Y`=2323
JOIN `phase_definitions` phase ON phase.`zoneId`=rotation.`QuestSortID` AND phase.`entry`=409 AND phase.`phaseId`='5609'
WHERE pool.`entry`=247587 AND pool.`type`=25 AND pool.`Data1`=pool.`entry`;
