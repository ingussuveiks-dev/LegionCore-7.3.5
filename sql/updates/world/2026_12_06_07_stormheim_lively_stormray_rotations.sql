-- Stormheim Lively Stormrays: one native state per 7.3.5 QuestV2CliTask expression.
-- Use the local 12-hour fishing schedule and the existing DB2 area groups.
INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`) VALUES
(41274,43200,10940,0,1,0,'7542',0,0),
(41602,43200,11250,0,1,0,'7847 8428',0,0),
(41603,43200,11251,0,1,0,'7694 7700 7701 7736',0,0);

-- Keep the existing QUESTTAKEN gates and also require the corresponding active rotation.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7541,403,0,0,60,0,41602,0,0,0,0,'','Lively Stormrays - active 41602 rotation'),
(23,7541,404,0,0,60,0,41274,0,0,0,0,'','Lively Stormrays - active 41274 rotation'),
(23,7541,405,0,0,60,0,41603,0,0,0,0,'','Lively Stormrays - active 41603 rotation');

-- The three placed fishing holes share an empty 65097 key. Use their existing per-pool catches.
UPDATE `gameobject_template` pool
JOIN `gameobject_loot_template` fish ON fish.`Entry`=pool.`entry` AND fish.`Item`=134570
  AND fish.`Reference`=0 AND fish.`Currency`=0 AND fish.`Chance`>0
LEFT JOIN `gameobject_loot_template` oldLoot ON oldLoot.`Entry`=pool.`Data1`
SET pool.`Data1`=pool.`entry`
WHERE pool.`entry` IN (247586,260006,260007) AND pool.`type`=25 AND pool.`Data1`=65097 AND oldLoot.`Entry` IS NULL;

UPDATE `gameobject_loot_template` fish
JOIN `gameobject_template` pool ON pool.`entry`=fish.`Entry` AND pool.`Data1`=fish.`Entry` AND pool.`type`=25
SET fish.`QuestRequired`=1
WHERE fish.`Entry` IN (247586,260006,260007) AND fish.`Item`=134570 AND fish.`Reference`=0 AND fish.`Currency`=0;
