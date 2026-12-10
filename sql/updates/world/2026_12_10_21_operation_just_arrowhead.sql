-- The garrison is an alternate offer for Rangari Ogir's quest after Operation: Surprise Party.
UPDATE `quest_template_addon` SET `PrevQuestID`=34682 WHERE `ID`=34720 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `ExclusiveGroup`=34717 WHERE `ID` IN (34717,34720) AND `ExclusiveGroup`=0;
