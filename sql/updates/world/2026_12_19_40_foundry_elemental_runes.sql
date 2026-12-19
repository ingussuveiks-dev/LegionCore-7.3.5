-- The Kirin Tor reward opens the rune collection. Three original tablets require 900 runes.
UPDATE `quest_template_addon` SET `PrevQuestID`=36007 WHERE `ID`=36013 AND `PrevQuestID`=0;
UPDATE `quest_template` SET `ItemDropQuantity1`=900 WHERE `ID`=36013 AND `ItemDrop1`=115510 AND `ItemDropQuantity1`=1;

-- The two twins and three Maidens share their respective encounters' weekly receipts.
INSERT IGNORE INTO `creature_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(76877,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Gruul'),
(77182,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Oregorger'),
(76806,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Blast Furnace'),
(76973,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Hansgar and Franzok'),
(76974,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Hansgar and Franzok'),
(76814,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Flamebender Kagraz'),
(77692,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Kromog'),
(76865,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Beastlord Darmac'),
(76906,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Operator Thogar'),
(77231,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Iron Maidens final death'),
(77477,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Iron Maidens final death'),
(77557,115510,0,0,100,1,23,0,9,9,'Elemental Runes: Iron Maidens final death'),
(77325,115510,0,0,100,1,23,0,27,27,'Elemental Runes: Blackhand');
