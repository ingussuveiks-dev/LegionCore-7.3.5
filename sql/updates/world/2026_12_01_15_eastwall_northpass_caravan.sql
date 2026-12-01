START TRANSACTION;

-- Restore the Eastwall quest actors on the floor beside the native quest locations.
INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`)
SELECT 25190075,45729,0,139,2271,1,1,'',2567.60,-4800.0,108.826,1.9,120,0 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=45729 AND `map`=0 AND `areaId`=2271)
  AND EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `id`=45729 AND `quest`=27488);

INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`)
SELECT 25190076,45417,0,139,2271,1,1,'',2578.0,-4793.0,105.991,2.4,120,0 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=45417 AND `map`=0 AND `areaId`=2271)
  AND EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=45417 AND `quest`=27487);

UPDATE `quest_template_addon` SET `PrevQuestID`=27465 WHERE `ID`=27466 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=27466 WHERE `ID`=27487 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=27487 WHERE `ID`=27488 AND `PrevQuestID`=0 AND `NextQuestID`=27489;

-- Keep the existing stationary carrier and its shared template. Only the Eastwall
-- spawn offers the ride, and the same wagon is visible outside Northpass Tower.
UPDATE `creature` SET `modelid`=33315,`npcflag`=`npcflag` | 16777216,`unit_flags`=768
WHERE `guid`=124143 AND `id`=45423 AND `map`=0 AND `areaId`=2271 AND `modelid` IN (0,11686,33315);
UPDATE `creature` SET `modelid`=33315
WHERE `guid`=129932 AND `id`=45423 AND `map`=0 AND `areaId`=2275 AND `modelid` IN (0,11686,33315);

INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`,`add_npc_flag`)
SELECT 45423,85393,1,0,0 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `npc_spellclick_spells` WHERE `npc_entry`=45423 AND `spell_id`=85393);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`,`add_npc_flag`)
SELECT p.entry,46598,1,0,0 FROM (SELECT 45782 AS entry UNION ALL SELECT 45783) p
WHERE NOT EXISTS (SELECT 1 FROM `npc_spellclick_spells` WHERE `npc_entry`=p.entry AND `spell_id`=46598);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 85393,'spell_northpass_caravan' FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id`=85393 AND `ScriptName`='spell_northpass_caravan');

-- This native destination appears in the earlier Eastern Plaguelands spell data.
INSERT INTO `spell_target_position` (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
SELECT 85393,0,2534.17,-4767.91,104.227,2.25017 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `spell_target_position` WHERE `id`=85393);

UPDATE `creature_template` SET `VehicleId`=491,`ScriptName`='npc_northpass_caravan'
WHERE `entry`=45782 AND `VehicleId` IN (0,491) AND `AIName`='' AND `ScriptName` IN ('','npc_northpass_caravan');
UPDATE `creature_template` SET `VehicleId`=491
WHERE `entry`=45783 AND `VehicleId` IN (0,491) AND `AIName`='' AND `ScriptName`='';

INSERT INTO `vehicle_template_accessory` (`EntryOrAura`,`accessory_entry`,`seat_id`,
    `offsetX`,`offsetY`,`offsetZ`,`offsetO`,`minion`,`description`,`summontype`,`summontimer`)
SELECT p.base,p.rider,p.seat,p.x,p.y,p.z,p.o,1,'Eastwall to Northpass caravan',8,0
FROM (SELECT 45782 AS base,45783 AS rider,0 AS seat,0.0 AS x,0.0 AS y,-0.0138889 AS z,0.0 AS o
      UNION ALL SELECT 45782,45433,1,3.47648,-0.788826,0.0,0.0
      UNION ALL SELECT 45782,45434,2,3.47648,0.788833,0.0,0.0
      UNION ALL SELECT 45783,46193,1,-0.05,0.0,-0.8,3.14159
      UNION ALL SELECT 45783,46194,2,0.2,0.0,-0.45,0.0
      UNION ALL SELECT 45783,46192,3,0.0,0.0,0.0,0.0) p
WHERE NOT EXISTS (SELECT 1 FROM `vehicle_template_accessory` WHERE `EntryOrAura`=p.base AND `seat_id`=p.seat);

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`)
SELECT p.speaker,p.line,0,'',12,0,100,46296+p.line,'Eastwall to Northpass caravan dialogue'
FROM (SELECT 46193 AS speaker,0 AS line UNION ALL SELECT 46192,1 UNION ALL SELECT 46194,2
      UNION ALL SELECT 46193,3 UNION ALL SELECT 46193,4 UNION ALL SELECT 46194,5
      UNION ALL SELECT 46194,6 UNION ALL SELECT 46194,7 UNION ALL SELECT 46192,8
      UNION ALL SELECT 46192,9 UNION ALL SELECT 46194,10 UNION ALL SELECT 46194,11
      UNION ALL SELECT 46193,12 UNION ALL SELECT 46192,13 UNION ALL SELECT 46193,14
      UNION ALL SELECT 46192,15 UNION ALL SELECT 46192,16 UNION ALL SELECT 46192,17
      UNION ALL SELECT 46193,18 UNION ALL SELECT 46192,19 UNION ALL SELECT 46193,20
      UNION ALL SELECT 46194,21) p
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=p.speaker AND `GroupID`=p.line);

-- Mapped from the Legion Eastwall and Northpass road textures and sampled on the extracted navigation mesh.
INSERT INTO `waypoint_data` (`id`,`point`,`position_x`,`position_y`,`position_z`) VALUES
(4578200,1,2534.170,-4767.910,104.227),
(4578200,2,2518.750,-4747.917,97.600),
(4578200,3,2510.940,-4738.805,94.116),
(4578200,4,2503.131,-4729.694,92.059),
(4578200,5,2500.000,-4726.042,90.820),
(4578200,6,2494.046,-4715.622,87.659),
(4578200,7,2490.077,-4708.676,84.816),
(4578200,8,2487.500,-4704.167,83.450),
(4578200,9,2484.972,-4688.368,81.441),
(4578200,10,2483.333,-4678.125,78.477),
(4578200,11,2486.142,-4670.635,76.599),
(4578200,12,2488.951,-4663.145,75.401),
(4578200,13,2492.708,-4653.125,75.166),
(4578200,14,2515.625,-4657.292,76.181),
(4578200,15,2536.458,-4653.125,77.371),
(4578200,16,2556.250,-4647.917,78.589),
(4578200,17,2579.167,-4638.542,80.430),
(4578200,18,2600.000,-4629.167,82.351),
(4578200,19,2617.450,-4619.394,84.153),
(4578200,20,2629.392,-4612.398,84.978),
(4578200,21,2650.000,-4598.958,84.964),
(4578200,22,2659.637,-4591.808,85.196),
(4578200,23,2682.292,-4575.000,86.854),
(4578200,24,2717.708,-4555.208,87.815),
(4578200,25,2745.833,-4537.500,88.744),
(4578200,26,2778.125,-4512.500,89.732),
(4578200,27,2792.565,-4498.662,90.245),
(4578200,28,2803.125,-4488.542,90.116),
(4578200,29,2822.917,-4460.417,89.988),
(4578200,30,2837.749,-4436.668,89.669),
(4578200,31,2854.352,-4406.846,89.268),
(4578200,32,2865.145,-4387.395,89.584),
(4578200,33,2867.068,-4383.887,85.714),
(4578200,34,2868.992,-4380.380,86.695),
(4578200,35,2870.915,-4376.873,89.830),
(4578200,36,2877.083,-4365.625,90.071),
(4578200,37,2889.583,-4333.333,90.660),
(4578200,38,2896.875,-4296.875,90.906),
(4578200,39,2902.083,-4265.625,91.535),
(4578200,40,2925.000,-4255.208,91.548),
(4578200,41,2955.208,-4244.792,91.460),
(4578200,42,2970.853,-4241.439,91.812),
(4578200,43,2984.375,-4238.542,93.243),
(4578200,44,2999.825,-4234.382,95.309),
(4578200,45,3011.458,-4231.250,96.238),
(4578200,46,3026.358,-4237.080,97.841),
(4578200,47,3035.417,-4240.625,99.711),
(4578200,48,3042.852,-4250.044,98.968),
(4578200,49,3047.810,-4256.323,97.592),
(4578200,50,3051.042,-4260.417,97.461),
(4578200,51,3054.724,-4261.979,97.461),
(4578200,52,3058.406,-4263.542,98.949),
(4578200,53,3062.149,-4262.132,97.461),
(4578200,54,3075.000,-4257.292,97.768),
(4578200,55,3096.875,-4255.208,98.660),
(4578200,56,3107.334,-4261.091,99.853),
(4578200,57,3113.542,-4264.583,101.786),
(4578200,58,3115.442,-4268.103,103.605),
(4578200,59,3120.456,-4274.336,107.424),
(4578200,60,3122.964,-4277.453,109.957),
(4578200,61,3127.978,-4283.687,114.057),
(4578200,62,3130.208,-4286.458,115.474),
(4578200,63,3146.875,-4312.500,127.235),
(4578200,64,3151.382,-4323.621,130.736),
(4578200,65,3154.386,-4331.035,132.326),
(4578200,66,3155.888,-4334.743,132.859),
(4578200,67,3156.600,-4336.500,132.707)
ON DUPLICATE KEY UPDATE `id`=VALUES(`id`);

COMMIT;
