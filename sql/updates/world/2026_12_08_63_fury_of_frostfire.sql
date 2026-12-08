-- The original Frostfire finale at the Altar of Kron.
INSERT IGNORE INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`,
     `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES
    (25394005, 72631, 1116, 6720, 6781, 1, 1, '', 6717.56, 3213.81, 259.134, 1.57, 35),
    (25394006, 76622, 1116, 6720, 6781, 1, 1, '', 6720, 3227, 258.489, 3.75, 300);

UPDATE `creature_template` SET `ScriptName`='npc_frostfire_kron'
WHERE `entry`=72631 AND `AIName`='' AND `ScriptName`='';

UPDATE `creature_template` SET `ScriptName`='npc_frostfire_first_anvil'
WHERE `entry`=76622 AND `AIName`='' AND `ScriptName`='';

UPDATE `quest_template_addon` SET `PrevQuestID`=32985 WHERE `ID`=33427 AND `PrevQuestID`=0;
