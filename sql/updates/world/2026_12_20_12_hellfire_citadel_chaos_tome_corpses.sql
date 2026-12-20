-- The guaranteed quest-only slot carries individual weekly rolls in LootMgr.
-- Entries outside the original ten boss corpses use their own encounter sources.
INSERT IGNORE INTO `creature_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(89890,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Fel Lord Zakuun'),
(90199,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Gorefiend'),
(90269,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Tyrant Velhari'),
(90284,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Iron Reaver'),
(90378,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Kilrogg Deadeye'),
(90435,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Kormrok'),
(90316,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Shadow-Lord Iskar'),
(91349,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Mannoroth'),
(91331,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Archimonde'),
(93068,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: Xhulhorac');
