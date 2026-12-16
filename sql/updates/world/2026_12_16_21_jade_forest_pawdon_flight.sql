START TRANSACTION;

-- The parked craft is outside Twinspire Keep, at the launch point in the local 5.4.8 snapshot.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES (19616280, 67067, 870, 5785, 6517, -54.1643, -1439.94, 138.501, 4.29016, 300)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;

-- The Recovered Gyrocopter uses the same display and provides the passenger seat used by this flight.
UPDATE `creature_template` SET `VehicleId` = 1801, `ScriptName` = 'npc_jade_forest_rell_gyrocopter'
WHERE `entry` = 67068 AND `VehicleId` = 0 AND `ScriptName` = '' AND `AIName` = '';

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (131866, 'spell_jade_forest_rell_gyrocopter')
ON DUPLICATE KEY UPDATE `ScriptName` = `spell_script_names`.`ScriptName`;

COMMIT;
