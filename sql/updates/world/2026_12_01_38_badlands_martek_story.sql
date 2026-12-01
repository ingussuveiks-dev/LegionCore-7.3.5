START TRANSACTION;

UPDATE `quest_template_addon` SET `PrevQuestID` = 27714 WHERE `ID` = 27715 AND `PrevQuestID` = 0;

UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_martek_storyteller'
WHERE `entry` = 4618 AND `ScriptName` = '';

-- Native credit targets seat 2, the Martek accessory sits in seat 3,
-- and the four native passenger spells board seat 4.
UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_martek_hog', `VehicleId` = 1191, `spell1` = 87851
WHERE `entry` = 46501 AND `ScriptName` = '' AND `VehicleId` = 0 AND `spell1` = 0;

UPDATE `creature_template` SET `ScriptName` = 'npc_badlands_martek_admirer'
WHERE `entry` IN (47123, 47124, 47125, 47126) AND `ScriptName` = '';

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(87830, 'spell_badlands_marteks_tale'), (87847, 'spell_badlands_marteks_tale'),
(87848, 'spell_badlands_marteks_tale'), (87849, 'spell_badlands_marteks_tale'),
(87851, 'spell_badlands_marteks_tale'), (87876, 'spell_badlands_marteks_tale'),
(87877, 'spell_badlands_marteks_tale'), (87878, 'spell_badlands_marteks_tale'),
(87879, 'spell_badlands_marteks_tale'), (87882, 'spell_badlands_marteks_tale'),
(87892, 'spell_badlands_marteks_tale'), (87895, 'spell_badlands_marteks_tale');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
 `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(13, 1, 87830, 0, 0, 31, 0, 3, 46501, 0, 0, 0, '', 'Blood elf ride targets Martek’s original hog'),
(13, 1, 87847, 0, 0, 31, 0, 3, 46501, 0, 0, 0, '', 'Night elf ride targets Martek’s original hog'),
(13, 1, 87848, 0, 0, 31, 0, 3, 46501, 0, 0, 0, '', 'Human ride targets Martek’s original hog'),
(13, 1, 87849, 0, 0, 31, 0, 3, 46501, 0, 0, 0, '', 'Orc ride targets Martek’s original hog');

INSERT IGNORE INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextID`, `MinTimer`, `MaxTimer`, `SpellID`, `comment`)
VALUES
(46501, 10, 0, '', 42, 0, 100, 0, 0, 0, 47198, 0, 0, 0, 'Blood falls from the sky'),
(46501, 12, 0, '', 42, 0, 100, 0, 0, 0, 47205, 0, 0, 0, 'Ride down the canyon'),
(46501, 13, 0, '', 42, 0, 100, 0, 0, 0, 47206, 0, 0, 0, 'Hog takes flight'),
(46501, 14, 0, '', 42, 0, 100, 0, 0, 0, 47209, 0, 0, 0, 'Martek sees Deathwing at the pillar'),
(46501, 15, 0, '', 42, 0, 100, 0, 0, 0, 47210, 0, 0, 0, 'Theldurin interrupts'),
(46501, 16, 0, '', 42, 0, 100, 0, 0, 0, 47212, 0, 0, 0, 'Martek ends the story'),
(46501, 20, 0, '', 42, 0, 100, 0, 0, 0, 47203, 0, 0, 0, 'Night elf chosen'),
(46501, 21, 0, '', 42, 0, 100, 0, 0, 0, 47202, 0, 0, 0, 'Human chosen'),
(46501, 22, 0, '', 42, 0, 100, 0, 0, 0, 47201, 0, 0, 0, 'Orc chosen'),
(46501, 23, 0, '', 42, 0, 100, 0, 0, 0, 47204, 0, 0, 0, 'Blood elf chosen'),
(46501, 24, 0, '', 42, 0, 100, 0, 0, 0, 47215, 0, 0, 0, 'Night elf flight'),
(46501, 25, 0, '', 42, 0, 100, 0, 0, 0, 47214, 0, 0, 0, 'Human flight'),
(46501, 26, 0, '', 42, 0, 100, 0, 0, 0, 47213, 0, 0, 0, 'Orc flight'),
(46501, 27, 0, '', 42, 0, 100, 0, 0, 0, 47216, 0, 0, 0, 'Blood elf flight');

COMMIT;
