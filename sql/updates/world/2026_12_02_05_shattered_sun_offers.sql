-- Theris and Torvos give these quests independently of the optional Isle
-- introduction. Retain the native actors, level, focus and corpse loot.
START TRANSACTION;

UPDATE `quest_template_addon`
SET `PrevQuestID`=0
WHERE `ID` IN (11526,11877) AND `PrevQuestID`=11550;

UPDATE `quest_template`
SET `ItemDrop1`=35231,`ItemDropQuantity1`=1
WHERE `ID`=11877 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
