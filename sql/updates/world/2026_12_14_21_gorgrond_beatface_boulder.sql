-- The captured Large Boulder placement is published privately for the accepted quest.
UPDATE `gameobject_template` SET `ScriptName`='go_gorgrond_beatface_boulder' WHERE `entry`=232258 AND `ScriptName`='';
DELETE FROM `gameobject` WHERE `guid`=117688 AND `id`=232258 AND `map`=1116;
UPDATE `creature_template` SET `ScriptName`='npc_gorgrond_beatface_boulder' WHERE `entry`=82296 AND `ScriptName`='';

-- The Alliance starter shares the cave approach shown in the WoD route.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(146980574,85432,1116,6721,7190,1,1,6972.98,872.132,93.2216,5.57301,180);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,33662,0,0,8,0,33685,0,0,0,0,'','Beatface - Horde Ambassador to the Ancient rewarded'),
(19,0,33662,0,0,8,0,33689,0,0,0,0,'','Beatface - Horde Plant Pruning rewarded'),
(19,0,36438,0,0,8,0,36437,0,0,0,0,'','Beatface - Alliance Ambassador to the Ancient rewarded'),
(19,0,36438,0,0,8,0,36436,0,0,0,0,'','Beatface - Alliance Plant Pruning rewarded');
