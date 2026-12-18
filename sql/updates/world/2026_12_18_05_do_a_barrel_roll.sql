-- Restore the downhill station reached by Suna's existing kite landing.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,
 `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
 (900912050,61820,870,5841,6383,1,1,3107.42,2846.02,470.63,5.9,120),
 (900912051,60553,870,5841,6383,1,1,3110.83,2848.18,470.90,1.94,120),
 (900912052,60483,870,5841,6294,1,1,3097.34,2871.26,470.77,3.8,45),
 (900912053,60483,870,5841,6294,1,1,3052,2881,445.64,4.2,45),
 (900912054,60483,870,5841,6294,1,1,3018.13,2908.65,429.21,4.5,45),
 (900912055,60483,870,5841,6294,1,1,2980,2930,418.63,5.0,45)
ON DUPLICATE KEY UPDATE `id`=VALUES(`id`),`map`=VALUES(`map`),`zoneId`=VALUES(`zoneId`),
 `areaId`=VALUES(`areaId`),`spawnMask`=VALUES(`spawnMask`),`phaseMask`=VALUES(`phaseMask`),
 `position_x`=VALUES(`position_x`),`position_y`=VALUES(`position_y`),`position_z`=VALUES(`position_z`),
 `orientation`=VALUES(`orientation`),`spawntimesecs`=VALUES(`spawntimesecs`);

UPDATE `creature_template` SET `faction`=35,`npcflag`=`npcflag`|16777216 WHERE `entry`=60553;
UPDATE `creature_template` SET `spell1`=120842,`ScriptName`='npc_ox_gate_keg_vehicle' WHERE `entry`=60552;
UPDATE `quest_template` SET `RewardNextQuest`=30992 WHERE `ID`=30991;
UPDATE `quest_template_addon` SET `PrevQuestID`=30991 WHERE `ID`=30992;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=60553 AND `SourceEntry`=116913 AND `ConditionTypeOrReference`=9 AND `ConditionValue1`=30991;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`Comment`)
VALUES (18,60553,116913,0,9,0,30991,'Ox Gate Keg Bomb requires the active barrel quest');

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
 ((116913,'spell_ox_gate_board_keg'),(120841,'aura_ox_gate_keg_fire'),(120842,'spell_ox_gate_ignite_keg'),
  (120842,'aura_ox_gate_keg_fuse'),(120843,'spell_ox_gate_detonate_keg'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
 (116913,'spell_ox_gate_board_keg'),(120841,'aura_ox_gate_keg_fire'),(120842,'spell_ox_gate_ignite_keg'),
 (120842,'aura_ox_gate_keg_fuse'),(120843,'spell_ox_gate_detonate_keg');
