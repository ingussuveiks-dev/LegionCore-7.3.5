UPDATE `creature_template` SET `npcflag`=`npcflag`|1,`ScriptName`='npc_silvermoon_intensifier_mages' WHERE `entry` IN (68085,68086,68430);
UPDATE `creature_template` SET `minlevel`=90,`maxlevel`=90,`HealthScalingExpansion`=4,`ScriptName`='npc_silvermoon_intensifier_sha' WHERE `entry`=68259;
UPDATE `creature_template` SET `minlevel`=90,`maxlevel`=90,`ScriptName`='npc_silvermoon_intensifier_lorthemar' WHERE `entry`=68084;
UPDATE `gameobject_template` SET `ScriptName`='go_silvermoon_intensifier_disc' WHERE `entry`=216484;

DELETE FROM `npc_text` WHERE `ID` IN (323300,323301,323302,323303);
INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`,`VerifiedBuild`) VALUES
(323300,1,70990,26972),(323301,1,70062,26972),(323302,1,70065,26972),(323303,1,70064,26972);

DELETE FROM `creature` WHERE (`guid`=202612191 AND `id`=68430) OR (`guid`=202612192 AND `id`=68086) OR
(`guid`=202612193 AND `id`=68085) OR (`guid`=202612194 AND `id`=68084);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`) VALUES
(202612191,68430,530,3487,3487,1,1,9890.54,-7449.71,14.966,1.68719,120,0),
(202612192,68086,530,3487,3487,1,1,9848.35,-7518.21,-9.152,5.84788,120,0),
(202612193,68085,530,3487,3487,1,1,9853.96,-7518.78,-9.152,3.5151,120,0),
(202612194,68084,530,3487,3487,1,1,9850.88,-7503.45,-4.005,4.84318,120,0);
