START TRANSACTION;

-- Target anchors retained in the 5.4.8 Twinspire Keep data.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `curhealth`, `spawntimesecs`)
VALUES
(19616240, 66301, 870, 5785, 6517, -132.09, -1564.79, 72.8406, 1, 180),
(19616241, 66302, 870, 5785, 6517, -145.786, -1348.41, 72.6644, 1, 180),
(19616242, 66303, 870, 5785, 6517, -184.344, -1402.44, 76.0401, 1, 180),
(19616243, 66304, 870, 5785, 6517, -144.274, -1421.62, 83.4558, 1, 180),
(19616244, 66304, 870, 5785, 6517, -144.679, -1450.91, 83.4558, 1, 180),
(19616245, 66304, 870, 5785, 6517, -144.792, -1465.23, 83.4558, 1, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (130373, 'spell_jade_forest_twinspire_airstrike')
ON DUPLICATE KEY UPDATE `ScriptName` = `spell_script_names`.`ScriptName`;

COMMIT;
