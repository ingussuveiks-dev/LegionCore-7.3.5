DELETE FROM `spell_target_position` WHERE `ID` IN (134619,134627,135109,135702);
INSERT INTO `spell_target_position` (`ID`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(134619,1106,5848.48,853.706,843.266,1.58),
(134627,870,-1159,-1233,29.5472,1.04),
(135109,1,9871,1884,1325.86,0.42),
(135702,870,-1777,2488,25.3303,1.18);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (134619,134627,135109,135702) AND
`ScriptName` IN ('spell_krasarang_campaign_portal','spell_krasarang_darnassus_credit','spell_krasarang_dalaran_credit');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(134619,'spell_krasarang_campaign_portal'),(134627,'spell_krasarang_campaign_portal'),
(135109,'spell_krasarang_campaign_portal'),(135702,'spell_krasarang_campaign_portal'),
(135109,'spell_krasarang_darnassus_credit'),(134619,'spell_krasarang_dalaran_credit');

DELETE FROM `gameobject` WHERE (`guid`=202612191 AND `id`=216710) OR (`guid`=202612192 AND `id`=216780) OR
(`guid`=202612193 AND `id`=216420) OR (`guid`=202612194 AND `id`=216607);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(202612191,216710,870,6134,6612,1,1,-1776,2490,25.2798,0,0,0,0,1,120,255,1),
(202612192,216780,1,141,141,1,1,9876,1882,1324.68,0,0,0,0,1,120,255,1),
(202612193,216420,870,6134,6369,1,1,-1160.42,-1233.33,29.5744,0,0,0,0,1,120,255,1),
(202612194,216607,1106,6611,6611,1,1,5847.25,867.271,843.754,0,0,0,0,1,120,255,1);

UPDATE `creature_template` SET `ScriptName`='npc_krasarang_campaign_portal_receivers' WHERE `entry` IN (68077,68106,68108);
DELETE FROM `creature` WHERE (`guid`=202612195 AND `id`=68077) OR (`guid`=202612196 AND `id`=68106) OR (`guid`=202612197 AND `id`=68108);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`) VALUES
(202612195,68077,1,141,141,1,1,9873.91,1885.42,1325.42,3.54,120,0),
(202612196,68106,1106,6611,6641,1,1,5840,868,842.195,5.87,120,0),
(202612197,68108,1106,6611,6611,1,1,5854,861,843.69,2.52,120,0);
