-- Both collections already use the original shared table for Rocket Car Parts.
-- Their required parts should be removed if the player abandons the accepted quest.
UPDATE `quest_template`
SET `ItemDrop1`=54809,`ItemDropQuantity1`=10
WHERE `ID` IN (25515,25516) AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0
  AND EXISTS (SELECT 1 FROM `quest_objectives` WHERE `QuestID`=`quest_template`.`ID` AND `Type`=1 AND `ObjectID`=54809 AND `Amount`=10);
