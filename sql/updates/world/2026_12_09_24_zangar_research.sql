START TRANSACTION;

-- Restore the English text already present in the matching quest locale records.
UPDATE `quest_template` q
JOIN `quest_template_locale` l ON l.`ID`=q.`ID` AND l.`locale`='enUS'
SET q.`LogTitle`=COALESCE(q.`LogTitle`,l.`LogTitle`),
    q.`LogDescription`=COALESCE(q.`LogDescription`,l.`LogDescription`),
    q.`QuestDescription`=COALESCE(q.`QuestDescription`,l.`QuestDescription`),
    q.`AreaDescription`=COALESCE(q.`AreaDescription`,l.`AreaDescription`),
    q.`QuestCompletionLog`=COALESCE(q.`QuestCompletionLog`,l.`QuestCompletionLog`)
WHERE q.`ID` IN (35146,36273);

UPDATE `quest_objectives` o
JOIN `quest_objectives_locale` l ON l.`ID`=o.`ID` AND l.`locale`='enUS'
SET o.`Description`=l.`Description`
WHERE o.`ID` IN (274542,274594) AND o.`Description` IS NULL;

-- The two research quests open together, and Dirgemire needs both rewards.
UPDATE `quest_template_addon` SET `PrevQuestID`=35146
WHERE `ID`=36284 AND `PrevQuestID`=0;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (15,16904,0,0,0,9,0,35146,0,0,0,0,'','Dr. Hadley Ricard rescue requires The Good Doctor'),
    (19,0,36285,0,0,8,0,36284,0,0,0,0,'','Dirgemire also requires A Fascinating Fungus rewarded');

-- Close the original rescue menu after its native 169852 credit cast.
INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`action_type`,`target_type`,`comment`)
SELECT 84633,0,1,0,61,100,72,7,'Dr. Hadley Ricard - After rescue credit - Close gossip'
FROM `smart_scripts`
WHERE `entryorguid`=84633 AND `source_type`=0 AND `id`=0 AND `link`=1 AND `action_param1`=169852;

UPDATE `gossip_menu_option` SET `OptionText`=REPLACE(`OptionText`,'Marybelle Waish','Marybelle Walsh')
WHERE `MenuID`=16904 AND `OptionID`=0;

COMMIT;
