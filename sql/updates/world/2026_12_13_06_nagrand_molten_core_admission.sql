UPDATE `quest_template_addon` SET `PrevQuestID`=0
WHERE `ID`=33928 AND `PrevQuestID`=33956;

UPDATE `quest_template_addon` SET `NextQuestID`=0
WHERE `ID`=33956 AND `NextQuestID`=33928;
