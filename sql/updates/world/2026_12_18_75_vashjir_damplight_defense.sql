-- The native cave controller coordinates the wave, Fathom-Lord and retreat across phases 4 and 8.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (299164,40163,0,5144,5006,1,12,-5198.69,3965.66,-14.008,0,120);

UPDATE `creature_template` SET `ScriptName`='npc_vashjir_damplight_defense' WHERE `entry`=40163 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_damplight_fathom_lord' WHERE `entry`=40161 AND `ScriptName`='';
UPDATE `creature_template` SET `AIName`='SmartAI',`ScriptName`='npc_vashjir_damplight_attacker'
WHERE `entry` IN (39397,40162) AND `AIName` IN ('','SmartAI') AND `ScriptName`='';

-- Restore the two TDB 735.00 Fathom-Stalker combat abilities without changing their targets or timing.
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
 `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(39397,0,0,0,0,0,100,0,5000,8000,12000,15000,11,86405,2,'Fathom-Stalker casts Shell Shock'),
(39397,0,1,0,0,0,100,0,4000,10000,10000,22000,11,86407,2,'Fathom-Stalker casts Opalescent Prison'),
(40162,0,0,0,0,0,100,0,5000,8000,12000,15000,11,86405,2,'Fathom-Stalker casts Shell Shock'),
(40162,0,1,0,0,0,100,0,4000,10000,10000,22000,11,86407,2,'Fathom-Stalker casts Opalescent Prison');

-- Use the camp's original defender placements during the two combat phases.
UPDATE `creature` SET `phaseMask`=13 WHERE (`guid`,`id`) IN ((160634,39389),(160633,40831),(160659,41896),
  (164119,40830),(164120,39387),(164121,39387),(164122,40830),(164123,40375),(164124,40375),(164125,40375),(164126,40375))
  AND `map`=0 AND `areaId`=5006 AND `phaseMask`=1;
UPDATE `creature` SET `phaseMask`=13 WHERE (`guid`,`id`) IN ((160656,39226),(160657,39874),(160658,39411),(161904,39877))
  AND `map`=0 AND `areaId`=5006 AND `phaseMask`=5;

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`Comment`) VALUES
(40161,0,0,'Before the day is done, you will all be slaves and corpses!',14,0,100,0,0,0,42265,'Damplight Fathom-Lord arrival'),
(40161,1,0,'Enough! Have your cave, little shaman.',14,0,100,0,0,0,40382,'Damplight Fathom-Lord retreat');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (75312,'spell_vashjir_damplight_tsunami');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,25164,0,0,8,0,25334,0,0,0,0,'','Backed Into a Corner opens after the spirit vision reward'),
(19,0,25221,0,0,8,0,25164,0,0,0,0,'','Rundown opens after the defense reward');
