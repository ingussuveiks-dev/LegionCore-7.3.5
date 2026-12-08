-- Discovery and other native acceptance paths both require rank two.
UPDATE `quest_template_addon`
SET `PrevQuestID` = 40016
WHERE `ID` = 40017 AND `PrevQuestID` = 0;
