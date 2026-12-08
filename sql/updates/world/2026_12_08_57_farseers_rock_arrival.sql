-- The original Frostwall offer leads to Draka on the rock above Drek'Thar's ritual.
UPDATE `creature_template` SET `ScriptName`='npc_frostfire_farseers_rock'
WHERE `entry` IN (72230,74253) AND `ScriptName`='' AND `AIName`='';

INSERT IGNORE INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`,
     `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES
    (25393997, 72230, 1116, 6720, 6871, 1, 1, '', 6584, 4014, 108.372, 4.77, 300),
    (25393998, 74253, 1116, 6720, 6871, 1, 1, '', 6585, 3998, 92.5821, 1.63, 300);

-- Their later offers follow the actual completed ritual.
UPDATE `quest_template_addon` SET `PrevQuestID`=32980 WHERE `ID` IN(32983,33444) AND `PrevQuestID`=0;
