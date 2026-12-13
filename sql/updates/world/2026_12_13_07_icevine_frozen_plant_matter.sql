-- TDB 735.00, original Icevine objective and its shared loot template.
INSERT IGNORE INTO `quest_objectives`
(`ID`,`QuestID`,`Type`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Flags2`,`TaskStep`,`Description`,`VerifiedBuild`,`Bugged`)
VALUES (273265,34960,1,0,112266,30,0,1,0,'',25549,0);

INSERT IGNORE INTO `gameobject_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (53408,112266,0,0,100,0,1,0,3,5,'Icevine');
