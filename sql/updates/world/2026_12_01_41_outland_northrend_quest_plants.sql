-- Keep the original gathering-node treasure IDs, locks and gathering spells.
START TRANSACTION;

INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES
(18443,23753,0,0,100,1,1,0,1,1,'Drycap Mushroom - A Debilitating Sickness'),
(23169,34974,0,0,100,1,1,0,1,1,'Bloodspore Carpel - The Wondrous Bloodspore');

UPDATE `quest_template`
SET `ItemDrop1`=23753,`ItemDropQuantity1`=1
WHERE `ID`=9442 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_template`
SET `ItemDrop1`=34974,`ItemDropQuantity1`=10
WHERE `ID`=11716 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
