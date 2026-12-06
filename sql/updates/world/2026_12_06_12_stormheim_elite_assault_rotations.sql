-- The original Stormheim assault elites already have objectives, spawns and phases.
-- Restore their six-hour rotation using the 7.3.5 task expression states.
INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`) VALUES
(46006,21600,13005,13074,1,1,'',0,0),
(46017,21600,13005,13083,1,1,'',0,0);

-- A saved QUESTTAKEN status alone cannot expose an elite outside its rotation.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7541,160,0,0,60,0,46006,0,0,0,0,'','Arkuthaz - active assault rotation'),
(23,7541,162,0,0,60,0,46017,0,0,0,0,'','Shel''drozul - active assault rotation');
