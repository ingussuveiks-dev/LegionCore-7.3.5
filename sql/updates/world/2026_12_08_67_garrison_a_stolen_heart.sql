-- The original A Stolen Heart target IDs and the Lunarfall finale turn-in.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
    (25394042,84356,1159,7078,7086,2,1,'',1873,263,76.6409,0,45),
    (25394043,84356,1331,7078,7211,2,1,'',1873,263,76.6409,0,45),
    (25394044,84356,1158,7078,7085,2,1,'',1873,263,77.0361,0,45),
    (25394045,84757,1153,7004,7103,2,1,'',5643,4527,118.943,3.14159,45),
    (25394046,84757,1330,7004,7210,2,1,'',5643,4527,118.943,3.14159,45),
    (25394047,84757,1152,7004,7096,2,1,'',5643,4527,118.943,3.14159,45),
    (25394048,84268,1159,7078,7086,2,1,'',1934.72,344.934,112.298,0,60),
    (25394049,84268,1331,7078,7211,2,1,'',1934.72,344.934,88.9666,0,60),
    (25394050,84268,1158,7078,7085,2,1,'',1934.72,344.934,88.8087,0,60);

UPDATE `creature_template` SET `ScriptName`='npc_garrison_azuka_escape', `faction`=14, `minlevel`=100, `maxlevel`=100, `baseattacktime`=2000
WHERE `entry` IN (84356,84757) AND `ScriptName`='' AND `AIName`='' AND `faction`=35 AND `minlevel`=1 AND `maxlevel`=1;

UPDATE `creature_template` SET `ScriptName`='npc_lunarfall_azuka_receiver'
WHERE `entry`=84268 AND `ScriptName`='' AND `AIName`='';

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,36248,0,0,6,0,67,0,0,0,0,'condition_frostwall_campaign_owner','A Stolen Heart - owner of rank two or three Frostwall');
