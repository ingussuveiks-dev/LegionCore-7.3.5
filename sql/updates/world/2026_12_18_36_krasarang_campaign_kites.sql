UPDATE `creature_template` SET `ScriptName`='npc_krasarang_campaign_kite_guide' WHERE `entry` IN (68681,68741);
UPDATE `creature_template` SET `ScriptName`='npc_krasarang_campaign_kite' WHERE `entry` IN (68719,68721,68723,68743,68744,68747);
UPDATE `creature_template` SET `ScriptName`='npc_krasarang_campaign_kite_receiver' WHERE `entry` IN (67840,67581,68287,67682,67948,68004);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (135336,135365,135367,135390,135391,135394) AND `ScriptName`='spell_krasarang_campaign_kite';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(135336,'spell_krasarang_campaign_kite'),(135365,'spell_krasarang_campaign_kite'),(135367,'spell_krasarang_campaign_kite'),
(135390,'spell_krasarang_campaign_kite'),(135391,'spell_krasarang_campaign_kite'),(135394,'spell_krasarang_campaign_kite');

DELETE FROM `creature` WHERE (`guid`=202612198 AND `id`=67840) OR (`guid`=202612199 AND `id`=67581) OR
(`guid`=202612200 AND `id`=68287) OR (`guid`=202612201 AND `id`=67682) OR (`guid`=202612202 AND `id`=67948) OR
(`guid`=202612203 AND `id`=68004);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`MovementType`) VALUES
(202612198,67840,870,6141,6519,1,1,1662,980,470.924,3.8,120,0),
(202612199,67581,870,5841,6114,1,1,2322,1268,514.509,4.76,120,0),
(202612200,68287,870,6141,6519,1,1,1733,886,487.074,3.06,120,0),
(202612201,67682,870,5841,6114,1,1,2449,1095,522.603,2.52,120,0),
(202612202,67948,870,6553,6484,1,1,834,194,503.42,1.31,120,0),
(202612203,68004,870,5841,6201,1,1,3681,1525,782.229,5.48,120,0);
