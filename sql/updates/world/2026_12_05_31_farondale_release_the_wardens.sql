UPDATE `world_quest_update` SET `AreaID`='7556'
WHERE `QuestID`=45058 AND `VariableID`=12771 AND `Timer`=21600 AND `AreaID`='';

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7334,1701,0,'7467',0,'Release the Wardens - Farondale assault');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (23,7334,1701,0,0,60,0,45058,0,0,0,0,'','Release the Wardens - active assault rotation'),
       (23,7334,1701,0,0,9,0,45058,0,0,0,0,'','Release the Wardens - current assault task'),
       (18,115969,230905,0,0,9,0,45058,0,0,0,0,'','Captured Scalewarden - active rescue task');

-- The ground heights come from the extracted 7.3.5 map at each placement.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT route.`guid`,route.`entry`,anchor.`map`,anchor.`zoneId`,anchor.`areaId`,1,1,'7467',
       anchor.`position_x`+3,anchor.`position_y`,route.`groundZ`+0.15,anchor.`orientation`,60
FROM (
 SELECT 25300700 AS `guid`,115969 AS `entry`,267124 AS `anchor`,79.4969 AS `groundZ`
 UNION ALL SELECT 25300701,115969,267154,77.6945 UNION ALL SELECT 25300702,115969,267188,107.848
 UNION ALL SELECT 25300703,115969,267147,83.984 UNION ALL SELECT 25300704,115969,267069,99.4187
 UNION ALL SELECT 25300705,115969,267086,69.6291 UNION ALL SELECT 25300706,115969,267136,85.0156
 UNION ALL SELECT 25300707,115969,267053,79.227 UNION ALL SELECT 25300708,115969,267176,90.0478
 UNION ALL SELECT 25300709,115969,267149,100.293
 UNION ALL SELECT 25300710,116025,267157,79.8585 UNION ALL SELECT 25300711,116025,267123,71.8443
 UNION ALL SELECT 25300712,116025,267205,136.732 UNION ALL SELECT 25300713,116026,267156,79.1469
 UNION ALL SELECT 25300714,116026,267178,83.3371 UNION ALL SELECT 25300715,116026,267462,106.588
 UNION ALL SELECT 25300716,116027,267167,60.7787 UNION ALL SELECT 25300717,116027,267120,75.6301
 UNION ALL SELECT 25300718,116027,267159,83.9286 UNION ALL SELECT 25300719,115558,267193,116.778
 UNION ALL SELECT 25300720,115558,267195,116.65 UNION ALL SELECT 25300721,115558,267199,134.333
 UNION ALL SELECT 25300722,117792,267073,113.408
) route JOIN `creature` anchor ON anchor.`guid`=route.`anchor` AND anchor.`map`=1220 AND anchor.`zoneId`=7334 AND anchor.`areaId`=7556
JOIN `creature_template` template ON template.`entry`=route.`entry`;

-- The native spell already credits the player. Consume the freed actor's click while it departs.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=115969 AND `AIName`='' AND `ScriptName`='';
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_chance`,`event_flags`,`event_param1`,
 `action_type`,`action_param1`,`target_type`,`comment`)
VALUES (115969,0,0,1,'',8,100,1,230905,83,16777216,1,'Captured Scalewarden - disable the rescue click after the native spell lands'),
       (115969,0,1,0,'',61,100,0,0,41,2000,1,'Captured Scalewarden - leave after being freed');
