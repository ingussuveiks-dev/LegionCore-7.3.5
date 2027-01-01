-- Woodsman Drake requires both Alliance Voldrune rewards before the thane.
-- The native negative exclusive group joins the two positive predecessor links.
UPDATE `quest_template_addon`
SET `NextQuestID`=12255
WHERE `ID` IN (12222,12223) AND `PrevQuestID`=0 AND `ExclusiveGroup`=-12256
  AND `NextQuestID`=-CAST(`ID` AS SIGNED);
