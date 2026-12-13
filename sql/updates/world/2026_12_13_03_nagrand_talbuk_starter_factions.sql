UPDATE `quest_template` SET `AllowableRaces`=824181837
WHERE `ID`=35356 AND `AllowableRaces`=18446744073709551615;
UPDATE `quest_template` SET `AllowableRaces`=234881970
WHERE `ID`=35377 AND `AllowableRaces`=18446744073709551615;

-- The same three Breezestrider loot templates carry distinct Alliance and Horde starters.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
 (1,78277,113107,0,0,6,0,469,0,0,0,0,'','Rangari Arrow is Alliance loot'),
 (1,78278,113107,0,0,6,0,469,0,0,0,0,'','Rangari Arrow is Alliance loot'),
 (1,78279,113107,0,0,6,0,469,0,0,0,0,'','Rangari Arrow is Alliance loot'),
 (1,78277,113109,0,0,6,0,67,0,0,0,0,'','Frostwolf Axe is Horde loot'),
 (1,78278,113109,0,0,6,0,67,0,0,0,0,'','Frostwolf Axe is Horde loot'),
 (1,78279,113109,0,0,6,0,67,0,0,0,0,'','Frostwolf Axe is Horde loot');
