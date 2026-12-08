-- Restore the two Frostwall and Lunarfall campaign encounter routes.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
    (25394018,84684,1159,7078,7086,2,1,'',1934.72,344.934,112.298,0,60),
    (25394019,84511,1159,7078,7086,2,1,'',1934.72,344.934,112.298,0,60),
    (25394020,84684,1331,7078,7211,2,1,'',1934.72,344.934,88.9666,0,60),
    (25394021,84511,1331,7078,7211,2,1,'',1934.72,344.934,88.9666,0,60),
    (25394022,84684,1158,7078,7085,2,1,'',1934.72,344.934,88.8087,0,60),
    (25394023,84511,1158,7078,7085,2,1,'',1934.72,344.934,88.8087,0,60),
    (25394024,84352,1159,7078,7086,2,1,'',1852,143,78.2913,3.14159,30),
    (25394025,84354,1159,7078,7086,2,1,'',1756,216,73.522,3.14159,30),
    (25394026,84355,1159,7078,7086,2,1,'',1693,136,74.5534,3.14159,30),
    (25394027,84352,1331,7078,7211,2,1,'',1852,143,78.2913,3.14159,30),
    (25394028,84354,1331,7078,7211,2,1,'',1756,216,73.522,3.14159,30),
    (25394029,84355,1331,7078,7211,2,1,'',1693,136,74.2978,3.14159,30),
    (25394030,84352,1158,7078,7085,2,1,'',1852,143,78.2913,3.14159,30),
    (25394031,84354,1158,7078,7085,2,1,'',1756,216,73.267,3.14159,30),
    (25394032,84355,1158,7078,7085,2,1,'',1693,136,74.124,3.14159,30),
    (25394033,84738,1153,7004,7103,2,1,'',5743,4497,132.184,0,30),
    (25394034,84741,1153,7004,7103,2,1,'',5588,4384,136.545,0,30),
    (25394035,84742,1153,7004,7103,2,1,'',5416,4569,155.689,0,30),
    (25394036,84738,1330,7004,7210,2,1,'',5743,4497,132.101,0,30),
    (25394037,84741,1330,7004,7210,2,1,'',5588,4384,139.258,0,30),
    (25394038,84742,1330,7004,7210,2,1,'',5416,4569,155.689,0,30),
    (25394039,84738,1152,7004,7096,2,1,'',5743,4497,132.009,0,30),
    (25394040,84741,1152,7004,7096,2,1,'',5588,4384,131.455,0,30),
    (25394041,84742,1152,7004,7096,2,1,'',5416,4569,155.689,0,30);

UPDATE `creature_template` SET `ScriptName`='npc_lunarfall_smoke_thorn'
WHERE `entry` IN (84684,84511) AND `ScriptName`='' AND `AIName`='';

UPDATE `creature_template` SET `ScriptName`='npc_garrison_burning_blade_guard', `faction`=14, `baseattacktime`=2000
WHERE `entry` IN (84352,84354,84355,84738,84741,84742) AND `ScriptName`='' AND `AIName`='' AND `faction`=35;

UPDATE `quest_template_addon` SET `PrevQuestID`=36160,`NextQuestID`=36162 WHERE `ID`=36161 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=36161 WHERE `ID`=36162 AND `PrevQuestID`=0;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,36161,0,0,6,0,469,0,0,0,0,'condition_lunarfall_smoke_owner','Where There Is Smoke - owner of rank two or three Lunarfall'),
    (19,0,36162,0,0,6,0,469,0,0,0,0,'condition_lunarfall_smoke_owner','A Stolen Heart - owner of rank two or three Lunarfall');
