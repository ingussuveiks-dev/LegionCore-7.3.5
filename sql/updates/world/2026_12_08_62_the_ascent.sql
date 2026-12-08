-- The First Anvil receives the escort at the original Legion quest pin.
INSERT IGNORE INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`,
     `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES
    (25394003, 74330, 1116, 6720, 6781, 1, 1, '', 6717.56, 3226.04, 258.156, 0.60, 300),
    (25394004, 72377, 1116, 6720, 6781, 1, 1, '', 6717, 3229, 258.225, 4.65, 300);

UPDATE `creature_template` SET `ScriptName`='npc_frostfire_first_anvil'
WHERE `entry` IN (74330,72377) AND `ScriptName`='' AND `AIName`='';
