START TRANSACTION;

-- The original shared questgiver is missing from the Hidden Clutch ridge.
INSERT IGNORE INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
SELECT 260265, 46654, 0, 3, 5592, 1, 1, '', -6522, -2396, 295.0, 3.5, 300
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id` = 46654 AND `map` = 0 AND
    `position_x` BETWEEN -6555 AND -6509 AND `position_y` BETWEEN -2409 AND -2378);

UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_rhea'
WHERE `entry` = 46654 AND `ScriptName` = '' AND `AIName` = 'SmartAI';
UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_rhea_camera'
WHERE `entry` = 46958 AND `ScriptName` = '' AND `AIName` = '';

-- Devastation follows the Gift belonging to the player's faction.
UPDATE `quest_template_addon` SET `PrevQuestID` = 0
WHERE `ID` = 27930 AND `PrevQuestID` = 27858;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
 `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(19, 0, 27858, 0, 0, 23, 0, 5592, 0, 0, 0, 0, '', 'Alliance Rhea scene starts at the Hidden Clutch'),
(19, 0, 27898, 0, 0, 23, 0, 5592, 0, 0, 0, 0, '', 'Horde Rhea scene starts at the Hidden Clutch'),
(19, 0, 27930, 0, 0, 8, 0, 27858, 0, 0, 0, 0, '', 'Devastation may follow the Alliance Gift'),
(19, 0, 27930, 0, 1, 8, 0, 27898, 0, 0, 0, 0, '', 'Devastation may follow the Horde Gift');

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(87446, 'spell_badlands_rhea_witness');

INSERT IGNORE INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextID`, `MinTimer`, `MaxTimer`, `SpellID`, `comment`)
VALUES
(46955, 0, 0, '', 42, 0, 100, 0, 0, 0, 46974, 0, 0, 0, 'Rhea leaves her notes'),
(46955, 2, 0, '', 42, 0, 100, 0, 0, 0, 46976, 0, 0, 0, 'Rhea collects the egg'),
(46955, 3, 0, '', 42, 0, 100, 0, 0, 0, 46977, 0, 0, 0, 'Rhea sees Deathwing'),
(46955, 4, 0, '', 42, 0, 100, 0, 0, 0, 46981, 0, 0, 0, 'Rhea speaks for the egg'),
(46957, 0, 0, '', 42, 0, 100, 0, 0, 0, 46979, 0, 0, 0, 'Deathwing confronts Rhea'),
(46957, 1, 0, '', 42, 0, 100, 0, 0, 0, 46980, 0, 0, 0, 'Deathwing threatens Rhea'),
(46957, 2, 0, '', 42, 0, 100, 0, 0, 0, 46982, 0, 0, 0, 'Deathwing denies mercy'),
(46957, 3, 0, '', 42, 0, 100, 0, 0, 0, 46983, 0, 0, 0, 'Deathwing burns the clutch');

COMMIT;
