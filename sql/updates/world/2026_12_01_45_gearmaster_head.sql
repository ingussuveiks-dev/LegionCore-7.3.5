-- The required head belongs to the accepted Gearmaster quest and is taken from Mechazod's corpse.
UPDATE `quest_template`
SET `ItemDrop1`=35486, `ItemDropQuantity1`=1
WHERE `ID` IN (11798,11909) AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `creature_loot_template`
SET `Chance`=100
WHERE `Entry`=25834 AND `Item`=35486 AND `QuestRequired`=1 AND `Chance` BETWEEN 98.5827 AND 98.5829;
