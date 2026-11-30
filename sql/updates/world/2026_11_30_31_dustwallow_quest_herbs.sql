-- Restore quest-only loot at the two original gathering-node references.
START TRANSACTION;

INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES
(22355,33112,0,0,100,1,1,0,1,1,'Witchbane - The Witch''s Bane'),
(22367,33175,0,0,100,1,1,0,1,1,'Wyrmtail - Catch a Dragon by the Tail');

UPDATE `quest_template`
SET `ItemDrop1`=33112,`ItemDropQuantity1`=9
WHERE `ID`=27189 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_template`
SET `ItemDrop1`=33175,`ItemDropQuantity1`=8
WHERE `ID`=27413 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
