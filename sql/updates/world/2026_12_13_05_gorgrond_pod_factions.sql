UPDATE `quest_template` SET `AllowableRaces`=234881970
WHERE `ID`=35021 AND `AllowableRaces`=18446744073709551615;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
 (1,80714,112378,0,0,6,0,67,0,0,0,0,'','Glowing Red Pod is Horde loot'),
 (1,80714,113260,0,0,6,0,469,0,0,0,0,'','Glowing Green Pod is Alliance loot');
