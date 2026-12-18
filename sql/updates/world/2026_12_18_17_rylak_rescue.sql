UPDATE `creature_template` SET `ScriptName` = 'npc_rylak_rescue_host'
WHERE `entry` = 78258 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_rylak_rescue_nisha'
WHERE `entry` IN (78678, 79106) AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_rylak_rescue_engineer'
WHERE `entry` = 78973 AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_rylak_rescue_receiver'
WHERE `entry` = 78937 AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_rylak_rescue_matriarch'
WHERE `entry` = 78899 AND `ScriptName` = '';

-- Departure and summit landings use the Legion route and the native quest POI.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
                        `orientation`, `npcflag`, `spawntimesecs`) VALUES
  (19616929, 78678, 1116, 6719, 6910, -1532.9, -1622.37, 8.53, 5.37, 16777216, 180),
  (19616930, 79106, 1116, 6719, 6910, -1364.87, -1802.08, 127.49, 1.67, 16777216, 180),
  (19616931, 78937, 1116, 6719, 6910, -1361.9, -2282.6, 22.33, 3.9, 2, 180)
ON DUPLICATE KEY UPDATE `guid` = `creature`.`guid`;
