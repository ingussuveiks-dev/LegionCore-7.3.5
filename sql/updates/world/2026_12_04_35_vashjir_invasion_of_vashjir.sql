-- The first Battlemaiden chapter uses the actual item focus and vehicle data.
START TRANSACTION;
INSERT IGNORE INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(800100,202699,0,5144,4967,1,1,-7199.92,4717.62,-594.558,0,1,300,255,1);

UPDATE `creature_template` SET `VehicleId`=694,`spell1`=75684,`spell2`=75678,`spell3`=76664,
  `ScriptName`='npc_vashjir_first_battlemaiden' WHERE `entry`=39584;
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_varkul' WHERE `entry`=41115;
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(77292,'spell_vashjir_battlemaiden_blade'),(73974,'spell_vashjir_first_battlemaiden'),(77007,'spell_vashjir_narshola_ward_credit'),(77283,'spell_vashjir_first_vision_reward');

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
  `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
  `ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,77292,0,0,31,0,3,41160,0,0,0,'','The blade finds the original first vision controller'),
(13,1,76861,0,0,31,0,3,41115,0,0,0,'','Sira kess Sea Witches weaken Varkul');
INSERT IGNORE INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(77287,0,-7199.92,4717.62,-594.558,0);
-- The first ruins and the later terrace use the phase masks sent by 73974 and 77359.
UPDATE `creature` SET `phaseMask`=2 WHERE `map`=0 AND `zoneId`=5144
  AND ((`guid`=162190 AND `id`=40978) OR (`guid`=162195 AND `id`=40640)
  OR (`guid`=162197 AND `id`=41050) OR (`guid` BETWEEN 161682 AND 161686 AND `id`=39602));
UPDATE `creature` SET `phaseMask`=1024 WHERE `map`=0 AND `zoneId`=5144 AND `areaId`=5090
  AND ((`guid` BETWEEN 161653 AND 161667 AND `id`=41108) OR (`guid` BETWEEN 162072 AND 162076 AND `id`=41117)
  OR (`guid` IN (162829,163256,163257,163259,163288,163289,163299) AND `id`=41050));
UPDATE `creature` SET `phaseMask`=1024,`position_x`=-7297.46,`position_y`=5295.96,`position_z`=-426.64,`orientation`=4.46993
  WHERE `guid`=161315 AND `id`=41115 AND `map`=0 AND `zoneId`=5144;

INSERT IGNORE INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(910800,41049,0,5144,5090,1,1024,-7299.73,4914.34,-426.64,1.62316,120),
(910801,39602,0,5144,4967,1,2,-7186.27,4707.5,-595.82,5.93412,90),
(910802,39602,0,5144,4967,1,2,-7119.95,4672.89,-606.229,1.67552,90),
(910803,39602,0,5144,4967,1,2,-7129.17,4727.33,-605.751,3.9968,90),
(910804,39602,0,5144,4967,1,2,-7118.96,4690.76,-606.229,0.959931,90),
(910805,39602,0,5144,4967,1,2,-7107.82,4727.75,-608.02,5.16617,90),
(910806,39602,0,5144,4967,1,2,-7110.52,4755.17,-606.229,3.97935,90),
(910807,39602,0,5144,4967,1,2,-7150.76,4769.04,-606.229,5.14872,90),
(910808,39602,0,5144,4967,1,2,-7124.06,4735.79,-606.445,3.83972,90),
(910809,39602,0,5144,4967,1,2,-7134.19,4739.12,-604.657,5.06145,90),
(910810,39602,0,5144,4967,1,2,-7100.63,4720.37,-608.02,3.64774,90),
(910811,39602,0,5144,4967,1,2,-7139.68,4677.12,-605.893,0.0523599,90),
(910812,39602,0,5144,4967,1,2,-7102.39,4715.07,-608.02,2.54818,90),
(910813,41108,0,5144,5090,1,1024,-7484.71,4967.08,-426.723,5.05652,90),
(910814,41108,0,5144,5090,1,1024,-7482.59,4963.02,-426.723,5.0405,90),
(910815,41108,0,5144,5090,1,1024,-7126.43,4909.24,-426.64,2.69149,90),
(910816,41108,0,5144,5090,1,1024,-7102.1,5101.82,-426.722,3.41626,90),
(910819,41108,0,5144,5090,1,1024,-7094.59,5140.36,-426.64,0.523599,90),
(910820,41108,0,5144,5090,1,1024,-7164.73,5177.42,-421.324,5.69276,90),
(910821,41108,0,5144,5090,1,1024,-7169.23,4967.21,-421.487,5.55015,90),
(910822,41108,0,5144,5090,1,1024,-6550.94,4798.23,-427.065,4.81711,90),
(910823,41108,0,5144,5090,1,1024,-7076.04,5187.26,-426.723,5.49361,90),
(910824,41108,0,5144,5090,1,1024,-7078.89,5184.45,-426.723,5.4936,90),
(910825,41102,0,5144,5090,1,1024,-7303.48,5296.2,-426.336,0.999145,90),
(910826,41102,0,5144,5090,1,1024,-7299.3,5296.38,-425.944,2.27611,90),
(910827,41108,0,5144,5090,1,1024,-6934.04,4986.53,-426.648,3.2422,90),
(910828,41108,0,5144,5090,1,1024,-6934.1,4982.77,-426.697,3.10205,90),
(910829,41108,0,5144,5090,1,1024,-6944.73,5007.4,-425.636,1.49248,90),
(910830,41108,0,5144,5090,1,1024,-6942.3,5103.27,-418.468,0.705057,90);

UPDATE `gameobject_template` SET `ScriptName`='go_vashjir_narshola_ward' WHERE `entry`=203185 AND `type`=10 AND `Data0`=1818;
UPDATE `gameobject` SET `phaseMask`=1024 WHERE `id`=203185 AND `map`=0 AND `zoneId`=5144;
COMMIT;
