-- Each original Highmaul encounter gives one quest roll. The two Twins share one weekly encounter receipt.
-- Group 2 keeps the 1–2 direct stones and the rare five-stone cluster mutually exclusive.
INSERT INTO `creature_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(78714,115280,0,0,90,1,23,2,1,2,'Legacy of the Sorcerer Kings: Kargath Bladefist'),
(78714,115981,0,0,10,1,23,2,1,1,'Legacy of the Sorcerer Kings: Kargath cluster'),
(77404,115280,0,0,90,1,23,2,1,2,'Legacy of the Sorcerer Kings: The Butcher'),
(77404,115981,0,0,10,1,23,2,1,1,'Legacy of the Sorcerer Kings: Butcher cluster'),
(78491,115280,0,0,90,1,23,2,1,2,'Legacy of the Sorcerer Kings: Brackenspore'),
(78491,115981,0,0,10,1,23,2,1,1,'Legacy of the Sorcerer Kings: Brackenspore cluster'),
(78948,115280,0,0,90,1,23,2,1,2,'Legacy of the Sorcerer Kings: Tectus'),
(78948,115981,0,0,10,1,23,2,1,1,'Legacy of the Sorcerer Kings: Tectus cluster'),
(78238,115280,0,0,90,1,23,2,1,2,'Legacy of the Sorcerer Kings: Pol after both Ogron deaths'),
(78238,115981,0,0,10,1,23,2,1,1,'Legacy of the Sorcerer Kings: Pol cluster'),
(78237,115280,0,0,90,1,23,2,1,2,'Legacy of the Sorcerer Kings: Phemos after both Ogron deaths'),
(78237,115981,0,0,10,1,23,2,1,1,'Legacy of the Sorcerer Kings: Phemos cluster'),
(79015,115280,0,0,90,1,23,2,1,2,'Legacy of the Sorcerer Kings: Ko''ragh'),
(79015,115981,0,0,10,1,23,2,1,1,'Legacy of the Sorcerer Kings: Ko''ragh cluster'),
(77428,115280,0,0,100,1,23,0,6,6,'Legacy of the Sorcerer Kings: Imperator Mar''gok')
ON DUPLICATE KEY UPDATE `Chance`=VALUES(`Chance`),`QuestRequired`=VALUES(`QuestRequired`),`LootMode`=VALUES(`LootMode`),
`GroupId`=VALUES(`GroupId`),`MinCount`=VALUES(`MinCount`),`MaxCount`=VALUES(`MaxCount`);
