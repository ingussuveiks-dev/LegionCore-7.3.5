START TRANSACTION;

UPDATE `quest_template_addon` SET `PrevQuestID` = 27713 WHERE `ID` = 27714 AND `PrevQuestID` = 0;

UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_lucien_storyteller'
WHERE `entry` = 2920 AND `ScriptName` = '';

-- Vehicle 324 supplies the hidden driver and a separate eighth seat for Deathwing.
UPDATE `creature_template`
SET `ScriptName` = 'npc_badlands_lucien_vehicle', `VehicleId` = 324, `spell1` = 87743, `spell2` = 87777
WHERE `entry` = 47080 AND `ScriptName` = '' AND `VehicleId` = 0 AND `spell1` = 0 AND `spell2` = 0;

UPDATE `gameobject_template` SET `ScriptName` = 'go_badlands_luciens_sun'
WHERE `entry` = 206550 AND `type` = 22 AND `data0` = 87814 AND `ScriptName` = '';

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(87743, 'spell_badlands_luciens_tale'), (87777, 'spell_badlands_luciens_tale'),
(87790, 'spell_badlands_luciens_tale'), (87802, 'spell_badlands_luciens_tale');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
 `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (13, 1, 87777, 0, 0, 31, 0, 3, 47097, 0, 0, 0, '', 'Search Cloud looks up the original cloud creature');

INSERT IGNORE INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextID`, `MinTimer`, `MaxTimer`, `SpellID`, `comment`)
VALUES
(47080, 0, 0, '', 42, 0, 100, 0, 0, 0, 47153, 0, 0, 0, 'Lucien begins his story'),
(47080, 1, 0, '', 42, 0, 100, 0, 0, 0, 47154, 0, 0, 0, 'Lucien begins to look in the clouds'),
(47080, 5, 0, '', 42, 0, 100, 0, 0, 0, 47170, 0, 0, 0, 'Lucien searches the first cloud'),
(47080, 6, 0, '', 42, 0, 100, 0, 0, 0, 47171, 0, 0, 0, 'Lucien searches the second cloud'),
(47080, 7, 0, '', 42, 0, 100, 0, 0, 0, 47173, 0, 0, 0, 'Lucien searches the third cloud'),
(47080, 8, 0, '', 42, 0, 100, 0, 0, 0, 47174, 0, 0, 0, 'Lucien searches the fourth cloud'),
(47080, 9, 0, '', 42, 0, 100, 0, 0, 0, 47163, 0, 0, 0, 'Lucien has looked in every cloud'),
(47080, 10, 0, '', 42, 0, 100, 0, 0, 0, 47164, 0, 0, 0, 'Lucien reveals the Sun'),
(47080, 11, 0, '', 42, 0, 100, 0, 0, 0, 47166, 0, 0, 0, 'Lucien catches Deathwing'),
(47080, 12, 0, '', 42, 0, 100, 0, 0, 0, 47167, 0, 0, 0, 'Lucien throws Deathwing west');

COMMIT;
