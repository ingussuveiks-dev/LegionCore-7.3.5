START TRANSACTION;

-- The patrol waypoints are already present but the flying spawns have no path assignment.
INSERT IGNORE INTO `creature_addon` (`guid`,`path_id`,`mount`,`bytes1`,`bytes2`,`emote`,`auras`)
SELECT `c`.`guid`,`c`.`guid`,`a`.`mount`,`a`.`bytes1`,`a`.`bytes2`,`a`.`emote`,`a`.`auras`
FROM `creature` AS `c`
JOIN `creature_template_addon` AS `a` ON `a`.`entry`=`c`.`id`
JOIN `waypoint_data` AS `w` ON `w`.`id`=`c`.`guid` AND `w`.`point`=1
WHERE `c`.`id`=77122 AND `c`.`map`=1116 AND `c`.`areaId`=6994 AND `c`.`MovementType`=2;

-- Keep the real seat-0 passenger after a harpoon removes its control-vehicle aura.
UPDATE `vehicle_template_accessory` SET `minion`=0, `summontype`=6, `summontimer`=20000
WHERE `EntryOrAura`=77122 AND `seat_id`=0 AND `accessory_entry`=77111;

UPDATE `creature_template` SET `ScriptName`='npc_frostfire_agurak_sky_rider'
WHERE `entry`=77111 AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (156304,'spell_frostfire_agurak_harpoon');

COMMIT;
