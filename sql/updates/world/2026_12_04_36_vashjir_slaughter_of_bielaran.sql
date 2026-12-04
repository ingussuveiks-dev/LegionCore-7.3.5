-- Restore the second native Battlefield vision entrance, phased route and reward.
START TRANSACTION;
UPDATE `spell_script_names` SET `ScriptName`='spell_vashjir_battlemaiden_avatar'
  WHERE `spell_id`=73974 AND `ScriptName`='spell_vashjir_first_battlemaiden';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(77565,'spell_vashjir_battlemaiden_avatar'),(77284,'spell_vashjir_second_vision_reward');

INSERT IGNORE INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(77590,0,-7298.87,5278.54,-426.723,0);

INSERT IGNORE INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(800101,202699,0,5144,5090,1,1,-7298.87,5278.54,-426.723,0,1,300,255,1);
UPDATE `creature_template` SET `VehicleId`=812,`spell1`=75684,`spell2`=75678,`spell3`=76664,
  `ScriptName`='npc_vashjir_second_battlemaiden' WHERE `entry`=41225;
UPDATE `creature_template` SET `faction`=1770 WHERE `entry`=42076 AND `faction`=14;
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_high_shaman' WHERE `entry`=41537 AND `AIName`='SmartAI' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_wavespeaker' WHERE `entry` IN(39881,40919) AND `AIName`='' AND `ScriptName`='';

-- Preserve the original bindings, speeches and execution. Admission and credit now belong to the actual rider.
UPDATE `smart_scripts` SET `link`=0,`event_flags`=`event_flags` & ~1,
  `action_type`=1,`action_param1`=0,`action_param2`=3000,`target_type`=1,`target_param1`=0,`target_param2`=0
  WHERE `entryorguid`=41457 AND `source_type`=0 AND `id`=0 AND `event_type`=38 AND `action_type`=11 AND `action_param1`=76489;
UPDATE `smart_scripts` SET `link`=0 WHERE `entryorguid`=41457 AND `source_type`=0 AND `id`=3 AND `link`=4 AND `event_type`=52;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND
  ((`entryorguid`=41457 AND `id`=5 AND `event_type`=61 AND `action_type`=33 AND `target_type`=18) OR
   (`entryorguid`=41457 AND `id`=1 AND `event_type`=61 AND `action_type`=1 AND `action_param1`=0) OR
   (`entryorguid`=41537 AND `id`=0 AND `event_type`=60 AND `action_type`=45 AND `target_param1`=41457) OR
   (`entryorguid`=41537 AND `id`=3 AND `event_type`=4 AND `action_type`=29 AND `target_type`=7));

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
  `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
  `ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,77292,0,1,31,0,3,41436,0,0,0,'','The blade finds the original second vision controller'),
(19,0,25858,0,0,22,0,0,0,0,0,0,'condition_vashjir_second_vision','Second vision audience with Lady Nazjar'),
(19,0,25859,0,0,22,0,0,0,0,0,0,'condition_vashjir_second_vision','Fight the ledge defenders in the second vision'),
(19,0,25861,0,0,22,0,0,0,0,0,0,'condition_vashjir_second_vision','Optional shaman encounter inside the second vision'),
(19,0,25862,0,0,22,0,0,0,0,0,0,'condition_vashjir_second_vision','Recover the original Crucible in the second vision'),
(19,0,25863,0,0,22,0,0,0,0,0,0,'condition_vashjir_second_vision','Carry the Crucible news in the second vision'),
(19,0,26191,0,0,22,0,0,0,0,0,0,'condition_vashjir_second_vision','Conclude the second vision at the original Lady Nazjar');

UPDATE `creature` SET `phaseMask`=1028 WHERE `guid`=910800 AND `id`=41049 AND `map`=0 AND `zoneId`=5144 AND `phaseMask`=1024;
UPDATE `creature` SET `phaseMask`=4 WHERE `map`=0 AND `zoneId`=5144 AND
  ((`guid`=160976 AND `id`=42076) OR (`guid`=161689 AND `id`=41456) OR
   (`guid`=161778 AND `id`=41476) OR (`guid`=202244 AND `id`=41457) OR (`guid`=202245 AND `id`=41537) OR
   (`guid` IN(160736,160737,160738,160739,160740,160741,160742,160743,160744,160745,160746,160747,160748,160879) AND `id`=41105));
UPDATE `gameobject` SET `phaseMask`=4 WHERE `guid`=106364 AND `id`=203305 AND `map`=0 AND `zoneId`=5144;

INSERT IGNORE INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(910831,42076,0,5144,5090,1,4,-7292.67,5274.76,-426.64,3.49066,120),
(910832,41455,0,5144,5090,1,4,-7334.91,4894.31,-426.64,2.54818,120),
(910833,42074,0,5144,4966,1,4,-7319.31,4428.81,-276.56,4.83456,120),
(910834,42076,0,5144,4966,1,4,-7311.65,4431.67,-276.56,4.59022,120),
(910840,41105,0,5144,4966,1,4,-7592.43,4020.74,-205.482,1.01313,90),
(910841,41105,0,5144,4966,1,4,-7597.54,4011.47,-207.482,1.06731,90),
(910842,41105,0,5144,4966,1,4,-7318.97,4091.73,-252.429,1.79168,90),
(910843,41105,0,5144,4966,1,4,-7318.63,4085.13,-252.665,1.28177,90),
(910844,41105,0,5144,4966,1,4,-7348.25,3906.4,-235.388,0.680678,90),
(910845,41105,0,5144,4966,1,4,-7341.71,3917.43,-236.898,0.122173,90),
(910846,41105,0,5144,4966,1,4,-7222.56,4282.62,-274.374,0.0612162,90),
(910847,41105,0,5144,4966,1,4,-7225.09,4285.99,-273.816,4.5385153,90),
(910848,41105,0,5144,4966,1,4,-7506.58,4163.8,-228.033,4.75682,90),
(910849,41105,0,5144,4966,1,4,-7507.81,4168.88,-227.414,2.61419,90);
COMMIT;
