-- Keep Zargrom's original Snowblind Mesa placement and combat data.
-- Give the spawn a dedicated phase so unrelated Highmountain quests cannot expose it.
UPDATE `phase_definitions` SET `phaseId`='8384 7474 7292 6544 5978 5975 5597 5169 5168 7468'
WHERE `zoneId`=7503 AND `entry`=120 AND `phaseId`='8384 7474 7292 6544 5978 5975 5597 5169 5168';

UPDATE `creature` SET `PhaseId`='7468'
WHERE `guid`=373504 AND `id`=117047 AND `map`=1220 AND `zoneId`=7503
  AND `PhaseId`='8384 7474 7292 6544 5978 5975 5597 5169 5168';

INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`) VALUES
(46279,21600,13003,13227,1,1,'7800',0,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7503,120,0,0,60,0,46279,0,0,0,0,'','Zargrom - active assault rotation');
