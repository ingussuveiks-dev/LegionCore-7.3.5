-- Both archives store one distinct Luring Totem transform under two placement IDs.
INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,
 `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(240194,203456,0,5145,5103,1,1,-5666.13,6319.87,-1080.05,2.68781,0,0,0.97437,0.22495,120,255,1);

UPDATE `gameobject_template` SET `ScriptName`='go_vashjir_luring_totem'
WHERE `entry`=203456 AND `type`=10 AND `Data1`=26111 AND `Data2`=24996 AND `ScriptName`='';

DELETE FROM `creature`
WHERE `guid` IN (159148,159149) AND `id`=41648 AND `map`=0 AND `areaId`=5103;

UPDATE `creature_template` SET `AIName`='SmartAI',`ScriptName`='npc_vashjir_ickthys'
WHERE `entry`=41648 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
 `action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(41648,0,0,0,0,100,15000,22000,34000,39000,11,79675,0,5,'Ick''thys - Cast Mental Battle'),
(41648,0,1,0,0,100,0,0,3400,4700,11,9613,64,2,'Ick''thys - Cast Shadow Bolt'),
(41648,0,2,0,0,100,8000,8000,20000,28000,11,79673,0,4,'Ick''thys - Cast Void Zone');

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`) VALUES
(41648,0,0,'',14,0,100,41989,'Ick''thys - Answer the Luring Totem');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
 `ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,78605,0,0,31,0,3,42145,0,0,0,'','Ick''thys beam - scripted Void Zone');
