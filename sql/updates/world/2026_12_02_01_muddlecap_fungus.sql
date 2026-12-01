-- The original gathering node 190399 uses treasure entry 24301.
START TRANSACTION;

INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (24301,38326,0,0,100,1,1,0,1,1,'Muddlecap Fungus - Mushroom Mixer');

UPDATE `quest_template`
SET `ItemDrop1`=38326,`ItemDropQuantity1`=10
WHERE `ID`=12514 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
