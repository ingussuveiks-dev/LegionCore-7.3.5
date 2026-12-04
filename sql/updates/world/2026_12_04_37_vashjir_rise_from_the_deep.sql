-- Restore the third Battlemaiden vision after the existing physical temple entrance.
START TRANSACTION;
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(78264,'spell_vashjir_battlemaiden_avatar'),(78266,'spell_vashjir_temple_orders'),
(78267,'spell_vashjir_temple_orders'),(78268,'spell_vashjir_temple_orders'),
(78329,'spell_vashjir_bridge_checkpoint'),(78330,'spell_vashjir_bridge_checkpoint'),
(78332,'spell_vashjir_final_phase_master'),
(77285,'spell_vashjir_third_vision_reward');

INSERT IGNORE INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(78262,0,-7271.96,5075.87,-241.702,0);
INSERT IGNORE INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(800102,202699,0,5144,5124,1,1,-7271.96,5075.87,-241.702,0,1,300,255,1);

UPDATE `creature_template` SET `VehicleId`=848,`spell1`=75684,`spell2`=77001,`spell3`=75678,`spell4`=76664,
  `ScriptName`='npc_vashjir_third_battlemaiden' WHERE `entry`=41986;
UPDATE `creature_template` SET `npcflag`=`npcflag` | 1,`ScriptName`='npc_vashjir_temple_orders'
  WHERE `entry` IN(41980,41985,41999) AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_guard_opponent'
  WHERE `entry`=41995 AND `ScriptName`='';

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
  `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
  `ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,77292,0,2,31,0,3,41484,0,0,0,'','The blade finds the original third vision controller'),
(19,0,25896,0,0,22,0,0,0,0,0,0,'condition_vashjir_third_vision','Devout Assembly requires the original upper Temple audience'),
(19,0,25629,0,0,22,0,0,0,0,0,0,'condition_vashjir_third_vision','Orders must be received from the real Temple Lady Nazjar'),
(19,0,25860,0,0,22,0,0,0,0,0,0,'condition_vashjir_third_vision','The attack follows the actual assembly and honor guard orders'),
(19,0,25951,0,0,22,0,0,0,0,0,0,'condition_vashjir_third_vision','The eastern bridge follows the actual Temple battle');

UPDATE `creature` SET `phaseMask`=`phaseMask` | 8 WHERE `map`=0 AND `zoneId`=5144 AND
  ((`guid`=160648 AND `id`=41980) OR (`guid`=163914 AND `id`=42077) OR
   (`guid` IN(163879,163888,163890,163898,163911,163913,163922,163925,163933,163965,163975) AND `id`=41985) OR
   (`guid` IN(163932,163897,163923,163937,163930,163939,163950,163974,163876,163947,163875,163903) AND `id`=41999));

-- The older world captures supply the original Temple and guard-opponent placements.
INSERT IGNORE INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(910860,41456,0,5144,5124,1,16392,-7274.84,5075.10,-242.354,6.21337,120),
(910870,41995,0,5144,4968,1,8,-7110.75,5088.27,-284.847,-1.24395,45),
(910871,41995,0,5144,4968,1,8,-7118.07,5057.19,-284.927,2.67068,45),
(910872,41995,0,5144,4968,1,8,-7274.77,5183.63,-267.677,-1.29943,45),
(910873,41995,0,5144,4968,1,8,-7347.72,4923.53,-284.877,0.609158,45),
(910874,41995,0,5144,4968,1,8,-7120.67,5187.7,-284.506,-1.79091,45),
(910875,41995,0,5144,4968,1,8,-7172.82,4911.76,-284.754,0.386861,45),
(910876,41995,0,5144,4968,1,8,-7084.1,5007.51,-284.877,-0.17627,45),
(910877,41995,0,5144,4968,1,8,-7487.42,5040.11,-284.877,-0.176474,45),
(910878,41995,0,5144,4968,1,8,-7411.32,5025.9,-284.896,5.62992,45),
(910879,41995,0,5144,4968,1,8,-7342.02,5240.31,-287.579,1.72806,45),
(910880,41995,0,5144,4968,1,8,-7421.67,4948.44,-284.877,0.60867,45),
(910881,41995,0,5144,4968,1,8,-7393.16,5133.55,-284.917,0.245553,45),
(910890,42057,0,5144,4968,1,8,-7387.34,4921.04,-282.611,-1.11927,90),
(910891,42057,0,5144,4968,1,8,-7389.3,4918.77,-282.611,-0.377398,90),
(910892,42057,0,5144,4968,1,8,-7350.23,5185.73,-284.903,-1.17883,90),
(910893,42057,0,5144,4968,1,8,-7452.82,5163.64,-282.611,1.06514,90),
(910894,42057,0,5144,4968,1,8,-7299.63,4991.53,-266.063,2.89505,90),
(910895,42057,0,5144,4968,1,8,-7298.56,5160.17,-266.063,-0.679503,90),
(910896,42057,0,5144,4968,1,8,-7296.06,5161.64,-266.063,-1.4038,90),
(910897,42057,0,5144,4968,1,8,-7299.19,5159.08,-266.063,-0.367672,90),
(910898,42057,0,5144,4968,1,8,-7248.4,4969.51,-284.607,-2.14338,90),
(910899,42057,0,5144,4968,1,8,-7449.63,4982.4,-282.611,3.50811,90),
(910900,42057,0,5144,4968,1,8,-7454.74,4984.42,-282.611,-1.42401,90),
(910901,42057,0,5144,4968,1,8,-7382,5088.9,-267.677,5.34071,90),
(910902,42057,0,5144,4968,1,8,-7212.61,5148.49,-266.306,-0.961619,90),
(910903,42057,0,5144,4968,1,8,-7211.69,5148.96,-266.264,-1.21499,90),
(910904,42057,0,5144,4968,1,8,-7241.51,5177.79,-284.688,3.99491,90),
(910905,42057,0,5144,5124,1,8,-7280.8,5114.79,-268.41,2.39803,90),
(910906,42057,0,5144,5124,1,8,-7278.7,5113.35,-268.57,5.35816,90),
(910907,42057,0,5144,5124,1,8,-7256.74,5085.25,-268.441,0.75126,90),
(910908,42057,0,5144,5124,1,8,-7278.4,5110.92,-268.639,2.99465,90),
(910909,42057,0,5144,5124,1,8,-7255.38,5081.65,-268.481,1.13554,90),
(910910,42057,0,5144,4968,1,8,-7243.8,5042.44,-263.071,3.98384,90);

INSERT IGNORE INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,
  `Duration`,`Sound`,`BroadcastTextID`,`MinTimer`,`MaxTimer`,`SpellID`,`comment`) VALUES
(42077,0,0,'',12,0,100,0,0,21796,42111,0,0,0,'Quel Dormir bridge advance'),
(42077,1,0,'',14,0,100,0,0,21798,43332,0,0,0,'Quel Dormir bridge assault'),
(42077,2,0,'',12,0,100,0,0,21799,43331,0,0,0,'Quel Dormir ritual near completion'),
(42077,3,0,'',12,0,100,0,0,21797,42165,0,0,0,'Quel Dormir reinforcements'),
(42077,4,0,'',12,0,100,0,0,21800,42168,0,0,0,'Quel Dormir victory'),
(42077,5,0,'',12,0,100,0,0,21801,42169,0,0,0,'Quel Dormir Battlemaiden recognition'),
(42077,6,0,'',12,0,100,0,0,21802,42170,0,0,0,'Quel Dormir champion title'),
(42077,7,0,'',12,0,100,0,0,21803,42171,0,0,0,'Quel Dormir summoning complete'),
(42077,8,0,'',12,0,100,0,0,21804,47079,0,0,0,'Quel Dormir closing line'),
(42073,0,0,'',14,0,100,0,0,21852,43348,0,0,0,'Quel Dormir formation address'),
(42073,1,0,'',14,0,100,0,0,21854,43346,0,0,0,'Quel Dormir battle cry'),
(42063,0,0,'',14,0,100,0,0,21525,43381,0,0,0,'Hagrim opening challenge');
COMMIT;
