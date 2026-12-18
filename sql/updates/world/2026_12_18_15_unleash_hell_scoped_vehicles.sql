-- The parked actor uses a scoped launch script. Its legacy automatic accessory
-- required a spell-click row and cannot board the original controllable turret.
DELETE FROM `vehicle_template_accessory` WHERE `EntryOrAura` = 66297 AND `accessory_entry` = 66299 AND `seat_id` = 0;

-- Keep the existing shared template behavior. Only privately published actors
-- need the native vehicle seats, command bar and encounter AI.
UPDATE `creature_template` SET `VehicleId` = 0, `ScriptName` = ''
WHERE `entry` = 66295 AND `VehicleId` = 2458 AND `ScriptName` = 'npc_unleash_hell_aircraft';
UPDATE `creature_template` SET `VehicleId` = 0, `spell1` = 0, `ScriptName` = ''
WHERE `entry` = 66299 AND `VehicleId` = 2459 AND `spell1` = 130396 AND `ScriptName` = 'npc_unleash_hell_turret';
UPDATE `creature_template` SET `ScriptName` = ''
WHERE `entry` IN (66397, 66398, 66435) AND `ScriptName` = 'npc_unleash_hell_target';
