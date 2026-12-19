-- The original Blast Furnace elemental finale owns the quest heart on all four raid difficulties.
INSERT IGNORE INTO `creature_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(76806,115479,0,0,100,1,23,0,1,1,'Heart of the Fury: Heart of the Mountain after the Blast Furnace encounter');
