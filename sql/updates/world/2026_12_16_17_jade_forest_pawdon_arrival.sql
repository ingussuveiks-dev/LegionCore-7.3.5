START TRANSACTION;

-- Paw'don and Twinspire placements from the 5.4.8 archive, matched to Legion's quest POI records.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `npcflag`, `spawntimesecs`)
VALUES
(19616246, 66292, 870, 5785, 6516, -459.513, -1901.63, 53.4028, 0, 3, 180),
(19616247, 66581, 870, 5785, 6534, -32.7039, -1441.03, 138.502, 0, 3, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_pawdon_rogers'
WHERE `entry` = 66292 AND `ScriptName` = '' AND `AIName` = '';

COMMIT;
