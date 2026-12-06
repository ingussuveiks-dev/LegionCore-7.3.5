-- Restore the missing 7.3.5 fishing world states using the server's 12-hour fishing schedule.
INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`) VALUES
(41265,43200,10931,0,1,0,'7352',0,0),
(41269,43200,10935,0,1,0,'7647 7667 7702',0,0),
(41596,43200,11244,0,1,0,'7800',0,0),
(41597,43200,11245,0,1,0,'8050',0,0),
(41598,43200,11246,0,1,0,'7334',0,0),
(41599,43200,11247,0,1,0,'7348',0,0);

-- Keep the native 7647 approach and admit the actual 41269 pool areas under the same rotation.
UPDATE `quest_template` quest
JOIN `world_quest_update` schedule ON schedule.`QuestID`=quest.`ID` AND schedule.`VariableID`=10935
  AND schedule.`AreaID`='7647 7667 7702'
SET quest.`AreaGroupID`=0 WHERE quest.`ID`=41269 AND quest.`AreaGroupID`=4653;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7334,401,0,0,60,0,41265,0,0,0,0,'','Huge Cursed Queenfish - active 41265 rotation'),
(23,7334,404,0,0,60,0,41599,0,0,0,0,'','Lively Cursed Queenfish - active 41599 rotation'),
(23,7334,406,0,0,60,0,41598,0,0,0,0,'','Lively Cursed Queenfish - active 41598 rotation'),
(23,7503,403,0,0,60,0,41597,0,0,0,0,'','Lively Highmountain Salmon - active 41597 rotation'),
(23,7503,405,0,0,60,0,41596,0,0,0,0,'','Lively Highmountain Salmon - active 41596 rotation'),
(23,7558,406,0,0,60,0,41269,0,0,0,0,'','Lively Mossgill Perch - active 41269 rotation');

-- Preserve the placed schools and link their existing catches when the old loot key is empty.
UPDATE `gameobject_template` pool
JOIN `gameobject_loot_template` fish ON fish.`Entry`=pool.`entry` AND fish.`Reference`=0 AND fish.`Currency`=0 AND fish.`Chance`>0
LEFT JOIN `gameobject_loot_template` oldLoot ON oldLoot.`Entry`=pool.`Data1`
SET pool.`Data1`=pool.`entry`
WHERE pool.`type`=25 AND oldLoot.`Entry` IS NULL AND (pool.`entry`,pool.`Data1`,fish.`Item`) IN
  ((254058,65092,134565),(247583,65094,134567),(260004,64266,134400),(260005,64266,134400),
   (259930,65097,134564),(259931,64264,134564));

UPDATE `gameobject_loot_template` fish
JOIN `gameobject_template` pool ON pool.`entry`=fish.`Entry` AND pool.`Data1`=fish.`Entry` AND pool.`type`=25
SET fish.`QuestRequired`=1
WHERE fish.`Reference`=0 AND fish.`Currency`=0 AND (fish.`Entry`,fish.`Item`) IN
  ((254058,134565),(247583,134567),(260004,134400),(260005,134400),(259930,134564),(259931,134564));
