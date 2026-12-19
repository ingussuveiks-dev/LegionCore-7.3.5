-- The two optional Undershell hunts are offered after Erunak's Ick'thys reward.
UPDATE `quest_template_addon` SET `PrevQuestID`=26111
WHERE `ID` IN (26132,26133) AND `PrevQuestID`=0;
