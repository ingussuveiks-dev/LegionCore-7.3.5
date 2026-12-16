-- Connect the Horde weekly quest offered by the Ashran instance to its follow-up.
-- Leave earlier links in place for characters who already completed them.
UPDATE `quest_template_addon`
SET `NextQuestID` = 38924
WHERE `ID` = 38923 AND `NextQuestID` = 0;

UPDATE `quest_template`
SET `RewardNextQuest` = 38924
WHERE `ID` = 38923 AND `RewardNextQuest` = 0;
