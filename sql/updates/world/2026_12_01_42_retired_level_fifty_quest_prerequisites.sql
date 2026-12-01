-- The original introductions are retired. Keep each active quest's giver and objectives.
START TRANSACTION;

UPDATE `quest_template_addon`
SET `PrevQuestID`=0
WHERE (`ID`,`PrevQuestID`) IN ((7141,7221),(7142,7222),(8280,8275),(9345,9344));

UPDATE `quest_template`
SET `ItemDrop1`=23205,`ItemDropQuantity1`=12
WHERE `ID`=9345 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
