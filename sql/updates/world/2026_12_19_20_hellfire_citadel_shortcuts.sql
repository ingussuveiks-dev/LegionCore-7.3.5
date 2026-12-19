-- Hellfire Citadel's entrance shortcuts reuse the native click spells and real raid destinations.
UPDATE `creature_template` SET `ScriptName`='npc_hfc_attunement_portal'
WHERE `entry` IN(96233,96234) AND `ScriptName`='' AND `AIName`='';

INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 19616952,96234,1448,7545,7707,114688,3952.6345,-756.7815,34.708,0.24733,300
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=19616952 OR (`id`=96234 AND `map`=1448));
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 19616953,96233,1448,7545,7707,114688,3991.4173,-746.9888,34.918,3.38893,300
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=19616953 OR (`id`=96233 AND `map`=1448));

INSERT INTO `creature_template_addon` (`entry`,`auras`) VALUES (96234,'189637'),(96233,'189668')
ON DUPLICATE KEY UPDATE `entry`=`creature_template_addon`.`entry`;

-- Keep the original waypoint IDs for the visible ascent from either side of the entrance.
INSERT INTO `waypoint_data_script` (`id`,`point`,`position_x`,`position_y`,`position_z`,`move_type`,`speed`) VALUES
(457700,1,3955.2693,-742.7082,41.8,1,17),
(457700,2,3960.5679,-726.9309,50.0,1,17),
(457700,3,3960.0443,-710.5609,56.0,1,17),
(457730,1,3982.4172,-735.8533,41.8,1,17),
(457730,2,3970.2636,-724.4827,50.0,1,17),
(457730,3,3962.9530,-709.8265,56.0,1,17)
ON DUPLICATE KEY UPDATE `id`=`waypoint_data_script`.`id`;

DELETE FROM `spell_script_names` WHERE `spell_id` IN(189647,189665)
  AND `ScriptName` IN('spell_hfc_attunement_flight','spell_hfc_attunement_flight_timeout');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(189647,'spell_hfc_attunement_flight'),(189665,'spell_hfc_attunement_flight'),
(189647,'spell_hfc_attunement_flight_timeout'),(189665,'spell_hfc_attunement_flight_timeout');
