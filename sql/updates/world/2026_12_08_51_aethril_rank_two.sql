-- Match the existing Ragged Strips of Silk loot condition at quest acceptance.
UPDATE `quest_template_addon`
SET `PrevQuestID` = 40014
WHERE `ID` = 40015 AND `PrevQuestID` = 0;
