-- The Cataclysm routes still offer these quests after their old introductions were retired.
-- Leave reputation, level, offer actors, objective items, repeatability and follow-up gates intact.
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID` IN (7737,13662) AND `PrevQuestID`=7722;
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=24740 AND `PrevQuestID`=24739;
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=25021 AND `PrevQuestID`=27081;
