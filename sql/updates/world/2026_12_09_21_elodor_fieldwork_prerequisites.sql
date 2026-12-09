-- Andren offers Engorged Goren once Exarch Hataaru has been introduced.
UPDATE `quest_template_addon` SET `PrevQuestID`=34785
WHERE `ID`=34786 AND `PrevQuestID`=0;

-- Chel's side quest opens after The Exarch Council.
UPDATE `quest_template_addon` SET `PrevQuestID`=34782
WHERE `ID`=34790 AND `PrevQuestID`=0;
