-- After the Kirin Tor upgrade, recover the original raid quest book from Ka'graz.
UPDATE `quest_template_addon` SET `PrevQuestID`=36007 WHERE `ID`=36010 AND `PrevQuestID`=0;

INSERT IGNORE INTO `creature_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(76814,115493,0,0,100,1,23,0,1,1,'Flamebender Tome: Flamebender Ka''graz');
