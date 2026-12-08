-- Restore the four released herb clusters at their original 7.3.5 quest map points.
START TRANSACTION;

UPDATE `quest_template` SET `LogTitle`='Dreamleaf Cluster' WHERE `ID`=41546 AND COALESCE(`LogTitle`,'')='';

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41228,43200,10892,0,1,0,'7724',0,0),
    (41544,43200,11193,0,1,0,'7725',0,0),
    (41545,43200,11194,0,1,0,'7535',0,0),
    (41546,43200,11195,0,1,0,'7680',0,0);

INSERT IGNORE INTO `phase_definitions`
    (`zoneId`,`entry`,`phasemask`,`PhaseId`,`PreloadMapID`,`VisibleMapID`,`UiWorldMapAreaID`,`flags`,`comment`)
VALUES
    (7503,1742,0,'6404',0,0,0,0,'Foxflower Cluster - Whitewater Wash'),
    (7503,1743,0,'6400',0,0,0,0,'Foxflower Cluster - Bloodhunt Highland'),
    (7334,1744,0,'6402',0,0,0,0,'Aethril Cluster - Challiane Terrace'),
    (7558,1745,0,'6403',0,0,0,0,'Dreamleaf Cluster - Lunarwing Shallows');

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`PhaseId`,`phaseMask`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`,`curmana`,`MovementType`)
VALUES
    (25310475,104376,1220,7503,7724,1,'6404',1,3845,4923,640.349,0,300,1,0,0),
    (25310476,104376,1220,7503,7725,1,'6400',1,5480,4409,677.034,0,300,1,0,0),
    (25310477,103842,1220,7334,7535,1,'6402',1,1379,7194,68.9007,0,300,1,0,0),
    (25310478,103844,1220,7558,7680,1,'6403',1,1756,6617,86.8575,0,300,1,0,0);

-- Reuse the native plant actors. All three profiles match the existing passive spellclick cluster.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (103842,103844,104376);
UPDATE `creature_template` SET `faction`=190, `unit_flags`=768, `unit_flags2`=2048 WHERE `entry`=103844;
DELETE FROM `npc_spellclick_spells`
WHERE (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) IN ((103842,205677,1,0),(104376,205192,1,0));
INSERT IGNORE INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`)
VALUES (103842,182302,1,0), (103844,182302,1,0), (104376,182302,1,0);

-- Trigger the authored credit spell after the 1.5-second gather lands on the plant.
INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
     `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
VALUES
    (103842,0,0,0,8,0,100,0,182302,0,0,0,85,205677,2,7,'Aethril Cluster - invoker casts credit after the gather lands'),
    (103844,0,0,0,8,0,100,0,182302,0,0,0,85,205680,2,7,'Dreamleaf Cluster - invoker casts credit after the gather lands'),
    (104376,0,0,0,8,0,100,0,182302,0,0,0,85,205192,2,7,'Foxflower Cluster - invoker casts credit after the gather lands');

-- Require the correct rotation and area at both click and spell-hit time. The two
-- Foxflower spawns share a template and a credit spell. Their area groups are disjoint.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1742,0,0,9,0,41228,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - active objective'),
    (23,7503,1742,0,0,60,0,41228,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - active rotation'),
    (23,7503,1742,0,0,23,0,7724,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - local area'),
    (18,104376,182302,0,0,9,0,41228,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - active objective'),
    (18,104376,182302,0,0,60,0,41228,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - active rotation'),
    (18,104376,182302,0,0,23,0,7724,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - local area'),
    (18,104376,182302,0,0,35,0,1,5,4,0,0,'','Foxflower Cluster - Whitewater Wash - within five yards'),
    (18,104376,182302,0,0,36,0,0,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - alive gatherer'),
    (22,1,104376,0,0,9,0,41228,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - active objective'),
    (22,1,104376,0,0,60,0,41228,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - active rotation'),
    (22,1,104376,0,0,23,0,7724,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - local area'),
    (22,1,104376,0,0,35,0,1,5,4,0,0,'','Foxflower Cluster - Whitewater Wash - within five yards'),
    (22,1,104376,0,0,36,0,0,0,0,0,0,'','Foxflower Cluster - Whitewater Wash - alive gatherer'),
    (23,7503,1743,0,0,9,0,41544,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - active objective'),
    (23,7503,1743,0,0,60,0,41544,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - active rotation'),
    (23,7503,1743,0,0,23,0,7725,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - local area'),
    (18,104376,182302,0,1,9,0,41544,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - active objective'),
    (18,104376,182302,0,1,60,0,41544,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - active rotation'),
    (18,104376,182302,0,1,23,0,7725,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - local area'),
    (18,104376,182302,0,1,35,0,1,5,4,0,0,'','Foxflower Cluster - Bloodhunt Highland - within five yards'),
    (18,104376,182302,0,1,36,0,0,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - alive gatherer'),
    (22,1,104376,0,1,9,0,41544,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - active objective'),
    (22,1,104376,0,1,60,0,41544,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - active rotation'),
    (22,1,104376,0,1,23,0,7725,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - local area'),
    (22,1,104376,0,1,35,0,1,5,4,0,0,'','Foxflower Cluster - Bloodhunt Highland - within five yards'),
    (22,1,104376,0,1,36,0,0,0,0,0,0,'','Foxflower Cluster - Bloodhunt Highland - alive gatherer'),
    (23,7334,1744,0,0,9,0,41545,0,0,0,0,'','Aethril Cluster - Challiane Terrace - active objective'),
    (23,7334,1744,0,0,60,0,41545,0,0,0,0,'','Aethril Cluster - Challiane Terrace - active rotation'),
    (23,7334,1744,0,0,23,0,7535,0,0,0,0,'','Aethril Cluster - Challiane Terrace - local area'),
    (18,103842,182302,0,0,9,0,41545,0,0,0,0,'','Aethril Cluster - Challiane Terrace - active objective'),
    (18,103842,182302,0,0,60,0,41545,0,0,0,0,'','Aethril Cluster - Challiane Terrace - active rotation'),
    (18,103842,182302,0,0,23,0,7535,0,0,0,0,'','Aethril Cluster - Challiane Terrace - local area'),
    (18,103842,182302,0,0,35,0,1,5,4,0,0,'','Aethril Cluster - Challiane Terrace - within five yards'),
    (18,103842,182302,0,0,36,0,0,0,0,0,0,'','Aethril Cluster - Challiane Terrace - alive gatherer'),
    (22,1,103842,0,0,9,0,41545,0,0,0,0,'','Aethril Cluster - Challiane Terrace - active objective'),
    (22,1,103842,0,0,60,0,41545,0,0,0,0,'','Aethril Cluster - Challiane Terrace - active rotation'),
    (22,1,103842,0,0,23,0,7535,0,0,0,0,'','Aethril Cluster - Challiane Terrace - local area'),
    (22,1,103842,0,0,35,0,1,5,4,0,0,'','Aethril Cluster - Challiane Terrace - within five yards'),
    (22,1,103842,0,0,36,0,0,0,0,0,0,'','Aethril Cluster - Challiane Terrace - alive gatherer'),
    (23,7558,1745,0,0,9,0,41546,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - active objective'),
    (23,7558,1745,0,0,60,0,41546,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - active rotation'),
    (23,7558,1745,0,0,23,0,7680,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - local area'),
    (18,103844,182302,0,0,9,0,41546,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - active objective'),
    (18,103844,182302,0,0,60,0,41546,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - active rotation'),
    (18,103844,182302,0,0,23,0,7680,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - local area'),
    (18,103844,182302,0,0,35,0,1,5,4,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - within five yards'),
    (18,103844,182302,0,0,36,0,0,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - alive gatherer'),
    (22,1,103844,0,0,9,0,41546,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - active objective'),
    (22,1,103844,0,0,60,0,41546,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - active rotation'),
    (22,1,103844,0,0,23,0,7680,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - local area'),
    (22,1,103844,0,0,35,0,1,5,4,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - within five yards'),
    (22,1,103844,0,0,36,0,0,0,0,0,0,'','Dreamleaf Cluster - Lunarwing Shallows - alive gatherer');

COMMIT;
