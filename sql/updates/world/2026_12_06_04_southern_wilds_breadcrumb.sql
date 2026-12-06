-- Farmer Gehaar offers his own breadcrumb; Prelate Luari keeps 35450.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`)
SELECT farmer.`entry`, receiver.`quest`
FROM `creature_template` farmer
JOIN `creature_questender` receiver ON receiver.`id` = 76200 AND receiver.`quest` = 35444
JOIN `quest_template` quest ON quest.`ID` = receiver.`quest` AND quest.`QuestSortID` = 6719
WHERE farmer.`entry` = 82256 AND (farmer.`npcflag` & 2) <> 0;

DELETE FROM `creature_queststarter`
WHERE `id` = 82256 AND `quest` = 35450 AND EXISTS
    (SELECT 1 FROM `creature_template` farmer
     JOIN `creature_questender` receiver ON receiver.`id` = 76200 AND receiver.`quest` = 35444
     JOIN `quest_template` quest ON quest.`ID` = receiver.`quest` AND quest.`QuestSortID` = 6719
     WHERE farmer.`entry` = 82256 AND (farmer.`npcflag` & 2) <> 0);

-- Each version ends at Prelate Reenu and can lead to Crippled Caravan.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
 `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
 `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (19, 0, 33786, 0, 0, 8, 0, 35444, 0, 0, 0, 0, '', 'Crippled Caravan - Farmer Gehaar breadcrumb'),
       (19, 0, 33786, 0, 1, 8, 0, 35450, 0, 0, 0, 0, '', 'Crippled Caravan - Prelate Luari breadcrumb'),
       (19, 0, 33786, 0, 2, 8, 0, 35459, 0, 0, 0, 0, '', 'Crippled Caravan - Lunarfall breadcrumb');

UPDATE `quest_template_addon` SET `PrevQuestID` = 0 WHERE `ID` = 33786 AND `PrevQuestID` = 35450;
