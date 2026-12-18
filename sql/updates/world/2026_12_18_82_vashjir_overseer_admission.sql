-- The officer sends each faction after Idra'kess once its three survivor jobs have been rewarded.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,25921,0,0,8,0,25918,0,0,0,0,'','Alliance Overseer requires Hopelessly Gearless'),
(19,0,25921,0,0,8,0,25919,0,0,0,0,'','Alliance Overseer requires Body Blows'),
(19,0,25921,0,0,8,0,25920,0,0,0,0,'','Alliance Overseer requires Still Valuable'),
(19,0,25995,0,0,8,0,25992,0,0,0,0,'','Horde Overseer requires Hopelessly Gearless'),
(19,0,25995,0,0,8,0,25993,0,0,0,0,'','Horde Overseer requires Body Blows'),
(19,0,25995,0,0,8,0,25994,0,0,0,0,'','Horde Overseer requires Still Valuable');
