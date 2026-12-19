-- The three independent Foundry finds must all be turned in before the Blackhand hunt.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,36014,0,0,8,0,36009,0,0,0,0,'','Blackhand Secret: Heart of the Fury rewarded'),
(19,0,36014,0,0,8,0,36010,0,0,0,0,'','Blackhand Secret: Flamebender Tome rewarded'),
(19,0,36014,0,0,8,0,36012,0,0,0,0,'','Blackhand Secret: Reverse Piracy rewarded');

INSERT IGNORE INTO `creature_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(77325,115523,0,0,100,1,23,0,1,1,'Blackhand Secret: Blackhand''s Severed Arm');
