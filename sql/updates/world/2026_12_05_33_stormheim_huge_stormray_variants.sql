UPDATE `world_quest_update` SET `AreaID`='7698 7847'
WHERE `QuestID`=41614 AND `VariableID`=11260 AND `Timer`=43200 AND `AreaID`='';
UPDATE `world_quest_update` SET `AreaID`='7541'
WHERE `QuestID`=41615 AND `VariableID`=11261 AND `Timer`=43200 AND `AreaID`='';

-- Keep the member of native group 4650 and include the actual water at the 41614 objective pin.
-- This quest's explicit rotation areas are used when the template has no area group.
UPDATE `quest_template` quest
JOIN `world_quest_update` schedule ON schedule.`QuestID`=quest.`ID` AND schedule.`VariableID`=11260 AND schedule.`AreaID`='7698 7847'
SET quest.`AreaGroupID`=0 WHERE quest.`ID`=41614 AND quest.`AreaGroupID`=4650;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (23,7541,401,0,0,60,0,41614,0,0,0,0,'','Huge Stormrays - active Helmouth Shallows rotation'),
       (23,7541,402,0,0,60,0,41615,0,0,0,0,'','Huge Stormrays - active Skold-Ashil rotation');

-- Restore each pool's loot without replacing its existing Stormrays or rare lure.
UPDATE `gameobject_template` pool
JOIN `gameobject_loot_template` fish ON fish.`Entry`=pool.`entry` AND fish.`Item`=124110 AND fish.`Reference`=0 AND fish.`Currency`=0
LEFT JOIN `gameobject_loot_template` oldLoot ON oldLoot.`Entry`=pool.`Data1`
SET pool.`Data1`=pool.`entry`
WHERE pool.`type`=25 AND oldLoot.`Entry` IS NULL
  AND ((pool.`entry`=254055 AND pool.`Data1`=64270) OR (pool.`entry`=254056 AND pool.`Data1`=64269));

INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
SELECT pool.`entry`,objective.`ObjectID`,0,0,100,1,1,0,1,3,'Huge Stormray quest catch'
FROM `gameobject_template` pool
JOIN `quest_objectives` objective ON objective.`Type`=1 AND objective.`Amount`=10 AND objective.`ObjectID`=134571
   AND ((pool.`entry`=254055 AND objective.`ID`=282569 AND objective.`QuestID`=41614)
     OR (pool.`entry`=254056 AND objective.`ID`=282570 AND objective.`QuestID`=41615))
WHERE pool.`type`=25 AND pool.`Data1`=pool.`entry`;

INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,
 `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
SELECT sites.`guid`,pool.`entry`,poi.`MapID`,quest.`QuestSortID`,sites.`area`,1,1,phase.`phaseId`,point.`X`,point.`Y`,0,0,
       0,0,0,1,300,255,1
FROM (SELECT 41614 AS `quest`,282569 AS `objective`,254055 AS `pool`,25300002 AS `guid`,401 AS `phase`,7847 AS `area`,3328 AS `x`,1907 AS `y`
      UNION ALL SELECT 41615,282570,254056,25300003,402,7541,2062,1402) sites
JOIN `quest_template` quest ON quest.`ID`=sites.`quest` AND quest.`QuestSortID`=7541
JOIN `quest_poi` poi ON poi.`QuestID`=quest.`ID` AND poi.`QuestObjectiveID`=sites.`objective` AND poi.`MapID`=1220
JOIN `quest_poi_points` point ON point.`QuestID`=poi.`QuestID` AND point.`Idx1`=poi.`Idx1` AND point.`X`=sites.`x` AND point.`Y`=sites.`y`
JOIN `phase_definitions` phase ON phase.`zoneId`=quest.`QuestSortID` AND phase.`entry`=sites.`phase`
JOIN `gameobject_template` pool ON pool.`entry`=sites.`pool` AND pool.`type`=25 AND pool.`Data1`=pool.`entry`;
