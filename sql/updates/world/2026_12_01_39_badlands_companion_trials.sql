START TRANSACTION;

-- New Kargath's Rhea is absent from the source world spawns. Place the
-- original questgiver at the matching 26972 quest POI and camp height.
INSERT IGNORE INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
SELECT 260264, 46654, 0, 3, 5565, 1, 1, '', -6726, -2456, 274.66, 3.65, 300
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id` = 46654 AND `map` = 0 AND
    `position_x` BETWEEN -6746 AND -6706 AND `position_y` BETWEEN -2476 AND -2436);

UPDATE `quest_template_addon` SET `PrevQuestID` = 27827
WHERE `ID` IN (27828, 27834, 27835) AND `PrevQuestID` = 0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
 `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(19, 0, 27829, 0, 0, 8, 0, 27828, 0, 0, 0, 0, '', 'Alliance Wrath of a Dragonflight requires Eric training'),
(19, 0, 27829, 0, 0, 8, 0, 27834, 0, 0, 0, 0, '', 'Alliance Wrath of a Dragonflight requires Baelog training'),
(19, 0, 27829, 0, 0, 8, 0, 27835, 0, 0, 0, 0, '', 'Alliance Wrath of a Dragonflight requires Olaf training'),
(19, 0, 27894, 0, 0, 8, 0, 27891, 0, 0, 0, 0, '', 'Horde Wrath of a Dragonflight requires Amakkar training'),
(19, 0, 27894, 0, 0, 8, 0, 27892, 0, 0, 0, 0, '', 'Horde Wrath of a Dragonflight requires Jurrix training'),
(19, 0, 27894, 0, 0, 8, 0, 27893, 0, 0, 0, 0, '', 'Horde Wrath of a Dragonflight requires Gargal training');

UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_companion'
WHERE `entry` IN (46855, 46856, 46857, 47021, 47022, 47024) AND `ScriptName` = '' AND `AIName` = '';

UPDATE `creature_template`
SET `spell1` = 87278, `spell2` = 87279, `spell3` = 87281, `spell4` = 87280, `spell5` = 87282, `spell6` = 87283
WHERE `entry` = 46855 AND `spell1` = 0 AND `spell2` = 0 AND `spell3` = 0 AND `spell4` = 0 AND `spell5` = 0 AND `spell6` = 0;

UPDATE `creature_template`
SET `spell1` = 87608, `spell2` = 87609, `spell3` = 87612, `spell4` = 87611, `spell5` = 87613, `spell6` = 87614
WHERE `entry` = 47021 AND `spell1` = 0 AND `spell2` = 0 AND `spell3` = 0 AND `spell4` = 0 AND `spell5` = 0 AND `spell6` = 0;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(87274, 'spell_badlands_companion_action'), (87275, 'spell_badlands_companion_action'),
(87276, 'spell_badlands_companion_action'), (87277, 'spell_badlands_companion_action'),
(87278, 'spell_badlands_companion_action'), (87279, 'spell_badlands_companion_action'),
(87280, 'spell_badlands_companion_action'), (87281, 'spell_badlands_companion_action'),
(87282, 'spell_badlands_companion_action'), (87283, 'spell_badlands_companion_action'),
(87593, 'spell_badlands_companion_action'), (87596, 'spell_badlands_companion_action'),
(87606, 'spell_badlands_companion_action'), (87607, 'spell_badlands_companion_action'),
(87608, 'spell_badlands_companion_action'), (87609, 'spell_badlands_companion_action'),
(87611, 'spell_badlands_companion_action'), (87612, 'spell_badlands_companion_action'),
(87613, 'spell_badlands_companion_action'), (87614, 'spell_badlands_companion_action');

COMMIT;
