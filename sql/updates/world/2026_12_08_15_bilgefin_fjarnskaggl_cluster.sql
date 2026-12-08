-- Restore the second native Fjarnskaggl Cluster, at the Bilgefin Shore quest pin.
START TRANSACTION;

UPDATE `quest_template` SET `LogTitle`='Fjarnskaggl Cluster' WHERE `ID`=41547;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41547,43200,11196,0,1,0,'7863',0,0);

INSERT IGNORE INTO `phase_definitions`
    (`zoneId`,`entry`,`phasemask`,`PhaseId`,`PreloadMapID`,`VisibleMapID`,`UiWorldMapAreaID`,`flags`,`comment`)
VALUES (7541,1746,0,'6405',0,0,0,0,'Fjarnskaggl Cluster - Bilgefin Shore');

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`PhaseId`,`phaseMask`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`,`curmana`,`MovementType`)
VALUES (25310479,104379,1220,7541,7863,1,'6405',1,3009,218,2.95892,0,300,1,0,0);

UPDATE `creature_template` SET `AIName`='SmartAI', `faction`=190, `unit_flags`=768, `unit_flags2`=2048 WHERE `entry`=104379;
INSERT IGNORE INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (104379,182302,1,0);

INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
     `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
VALUES (104379,0,0,0,8,0,100,0,182302,0,0,0,85,205682,2,7,'Bilgefin Fjarnskaggl Cluster - invoker casts credit after the gather lands');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7541,1746,0,0,9,0,41547,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - active objective'),
    (23,7541,1746,0,0,60,0,41547,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - active rotation'),
    (23,7541,1746,0,0,23,0,7863,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - local area'),
    (18,104379,182302,0,0,9,0,41547,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - active objective'),
    (18,104379,182302,0,0,60,0,41547,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - active rotation'),
    (18,104379,182302,0,0,23,0,7863,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - local area'),
    (18,104379,182302,0,0,35,0,1,5,4,0,0,'','Bilgefin Fjarnskaggl Cluster - within five yards'),
    (18,104379,182302,0,0,36,0,0,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - alive gatherer'),
    (22,1,104379,0,0,9,0,41547,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - active objective'),
    (22,1,104379,0,0,60,0,41547,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - active rotation'),
    (22,1,104379,0,0,23,0,7863,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - local area'),
    (22,1,104379,0,0,35,0,1,5,4,0,0,'','Bilgefin Fjarnskaggl Cluster - within five yards'),
    (22,1,104379,0,0,36,0,0,0,0,0,0,'','Bilgefin Fjarnskaggl Cluster - alive gatherer');

COMMIT;
