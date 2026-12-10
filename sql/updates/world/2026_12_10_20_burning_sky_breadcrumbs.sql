-- Keep RewardNextQuest on the three introductions so turning one in can still offer Burning Sky.
UPDATE `quest_template_addon` SET `NextQuestID`=0
WHERE `ID` IN (33577,34685,36843) AND `NextQuestID`=33740;
