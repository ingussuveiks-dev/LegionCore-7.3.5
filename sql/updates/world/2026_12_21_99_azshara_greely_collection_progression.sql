-- Both collection offers follow delivery of the reactor core. Their rewards jointly open Befriending Giants.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,14370,0,0,8,0,14310,0,0,0,0,'','Mysterious Azsharite: Greely has received the reactor core'),
(19,0,14371,0,0,8,0,14310,0,0,0,0,'','A Gigantic Snack: Greely has received the reactor core'),
(19,0,14377,0,0,8,0,14370,0,0,0,0,'','Befriending Giants: Greely has received the Azsharite samples'),
(19,0,14377,0,0,8,0,14371,0,0,0,0,'','Befriending Giants: Greely has received the Mistwing carcasses');
