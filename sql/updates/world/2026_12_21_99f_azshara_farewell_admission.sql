-- Azuregos offers Farewell, Minnow to the Horde after all three Bitter Reaches rewards.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
     `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,14392,0,0,6,0,67,0,0,0,0,'','Farewell, Minnow - Horde offer'),
    (19,0,14392,0,0,8,0,14261,0,0,0,0,'','Farewell, Minnow - Ice Cold rewarded'),
    (19,0,14392,0,0,8,0,14297,0,0,0,0,'','Farewell, Minnow - Pro-liberation rewarded'),
    (19,0,14392,0,0,8,0,24467,0,0,0,0,'','Farewell, Minnow - Fade to Black rewarded')
ON DUPLICATE KEY UPDATE `Comment` = `conditions`.`Comment`;
