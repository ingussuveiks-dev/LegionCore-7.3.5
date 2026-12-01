-- Remove a retrieved scout pack if its quest is abandoned.
UPDATE `quest_template`
SET `ItemDrop1`=CASE `ID` WHEN 10583 THEN 30658 WHEN 10601 THEN 30659 END, `ItemDropQuantity1`=1
WHERE `ID` IN (10583,10601) AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;
