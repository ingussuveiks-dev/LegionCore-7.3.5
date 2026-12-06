-- Keep the placed cluster and the 7.3.5 one-cluster objective.
INSERT IGNORE INTO `world_quest_update`
(`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`) VALUES
(41296,43200,10966,0,1,0,'7541',0,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,7541,128,0,0,60,0,41296,0,0,0,0,'','Fjarnskaggl Cluster - active rotation'),
(18,103846,182302,0,0,9,0,41296,0,0,0,0,'','Fjarnskaggl Cluster - active player objective'),
(18,103846,182302,0,0,60,0,41296,0,0,0,0,'','Fjarnskaggl Cluster - scheduled world quest'),
(18,103846,182302,0,0,35,0,1,5,4,0,0,'','Fjarnskaggl Cluster - at the cluster'),
(18,103846,182302,0,0,36,0,0,0,0,0,0,'','Fjarnskaggl Cluster - alive gatherer'),
(22,1,103846,0,0,9,0,41296,0,0,0,0,'','Fjarnskaggl Cluster - gatherer still has the quest'),
(22,1,103846,0,0,60,0,41296,0,0,0,0,'','Fjarnskaggl Cluster - rotation still active'),
(22,1,103846,0,0,35,0,1,5,4,0,0,'','Fjarnskaggl Cluster - gatherer still at the cluster'),
(22,1,103846,0,0,36,0,0,0,0,0,0,'','Fjarnskaggl Cluster - gatherer still alive');

-- The 1.5-second gather cast blocked the concurrent credit cast with SPELL_FAILED_SPELL_IN_PROGRESS.
-- Cast the original credit spell only after the actual gather spell lands on this cluster.
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
 `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(103846,0,0,0,8,0,100,0,182302,0,0,0,85,205682,2,7,'Fjarnskaggl Cluster - completed gather hit - invoker casts original credit');

DELETE click FROM `npc_spellclick_spells` click
JOIN `smart_scripts` gather ON gather.`entryorguid`=click.`npc_entry` AND gather.`source_type`=0 AND gather.`id`=0
 AND gather.`event_type`=8 AND gather.`event_param1`=182302 AND gather.`action_type`=85 AND gather.`action_param1`=205682
WHERE click.`npc_entry`=103846 AND click.`spell_id`=205682 AND click.`cast_flags`=1 AND click.`user_type`=0;
