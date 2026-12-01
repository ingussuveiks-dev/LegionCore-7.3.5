START TRANSACTION;

UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_theldurin_storyteller'
WHERE `entry` = 2785 AND `ScriptName` = '';

-- Vehicle 227 supplies a hidden controlling passenger like the native Durotar fable.
UPDATE `creature_template`
SET `ScriptName` = 'npc_badlands_theldurin_vehicle', `VehicleId` = 227, `spell1` = 86561
WHERE `entry` = 46466 AND `ScriptName` = '' AND `VehicleId` = 0 AND `spell1` = 0;

UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_story_enemy'
WHERE `entry` IN (46467, 46471) AND `ScriptName` = '';

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(86561, 'spell_badlands_theldurins_fist'), (86563, 'spell_badlands_theldurins_fist'), (86564, 'spell_badlands_theldurins_fist');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
 `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (13, 1, 86564, 0, 0, 31, 0, 5, 206108, 0, 0, 0, '', 'Theldurin Fist opens the original rock heap');

INSERT IGNORE INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextID`, `MinTimer`, `MaxTimer`, `SpellID`, `comment`)
VALUES
(46466, 10, 0, '', 42, 0, 100, 0, 0, 0, 46563, 0, 0, 0, 'Theldurin story begins'),
(46466, 11, 0, '', 42, 0, 100, 0, 0, 0, 46564, 0, 0, 0, 'Deathwing flies over the canyon'),
(46466, 12, 0, '', 42, 0, 100, 0, 0, 0, 46565, 0, 0, 0, 'Theldurin proposes a punch'),
(46466, 13, 0, '', 42, 0, 100, 0, 0, 0, 46567, 0, 0, 0, 'The rock elementals appear'),
(46466, 14, 0, '', 42, 0, 100, 0, 0, 0, 46568, 0, 0, 0, 'Theldurin challenges the elementals'),
(46466, 15, 0, '', 42, 0, 100, 0, 0, 0, 46580, 0, 0, 0, 'Theldurin challenges Deathwing');

COMMIT;
