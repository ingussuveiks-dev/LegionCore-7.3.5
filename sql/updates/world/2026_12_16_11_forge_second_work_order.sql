-- Restore the documented WoD beta offer for the Alliance second Forge order.
UPDATE `quest_template_addon`
SET `PrevQuestID` = 35168
WHERE `ID` = 35172 AND `PrevQuestID` = 0;

UPDATE `quest_template` AS quest
JOIN `quest_template_locale` AS loc ON loc.`ID` = quest.`ID` AND loc.`locale` = 'enUS'
SET quest.`LogTitle` = COALESCE(NULLIF(quest.`LogTitle`, ''), loc.`LogTitle`),
    quest.`LogDescription` = COALESCE(NULLIF(quest.`LogDescription`, ''), loc.`LogDescription`),
    quest.`QuestDescription` = COALESCE(NULLIF(quest.`QuestDescription`, ''), loc.`QuestDescription`)
WHERE quest.`ID` = 35172;

INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`,
     `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (19, 0, 35172, 0, 0, 6, 0, 469, 0, 0, 0, 0, '', 'Second Blacksmithing Work Order - Alliance offer')
ON DUPLICATE KEY UPDATE `Comment` = `conditions`.`Comment`;

INSERT INTO `creature_queststarter` (`id`, `quest`)
VALUES (77359, 35172)
ON DUPLICATE KEY UPDATE `id` = `creature_queststarter`.`id`;
