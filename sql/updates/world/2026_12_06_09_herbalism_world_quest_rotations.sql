-- Restore the local 12-hour herbalism rotations from the 7.3.5 client world states.
INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`) VALUES
(41299,43200,10969,0,1,0,'7608',0,0),
(41529,43200,11176,0,1,0,'7554 7571 7633',0,0);

-- All three Azsuna areas already contain the same authored, phased quest plant.
UPDATE `quest_template` quest
JOIN `world_quest_update` schedule ON schedule.`QuestID`=quest.`ID` AND schedule.`VariableID`=11176
  AND schedule.`AreaID`='7554 7571 7633'
SET quest.`AreaGroupID`=0 WHERE quest.`ID`=41529 AND quest.`AreaGroupID`=4674;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7541,129,0,0,60,0,41299,0,0,0,0,'','Flourishing Fjarnskaggl - active rotation'),
(23,7334,110,0,0,60,0,41529,0,0,0,0,'','Bushy Aethril - active rotation');

-- 62227 is the shared Flourishing Foxflower receipt. Preserve it for its other users.
-- Each of these herb templates already has a distinct quest item and direct quest-only loot row.
UPDATE `gameobject_template` plant
JOIN `gameobject_loot_template` loot ON loot.`Entry`=plant.`entry` AND loot.`QuestRequired`=1
  AND loot.`Currency`=0 AND loot.`Reference`=0 AND loot.`Chance`=100
SET plant.`Data1`=plant.`entry`
WHERE plant.`type`=50 AND plant.`Data0`=29
  AND (plant.`entry`,plant.`Data1`,plant.`questItem1`,loot.`Item`) IN
      ((247607,62227,140958,140958),(248022,65104,140951,140951));
