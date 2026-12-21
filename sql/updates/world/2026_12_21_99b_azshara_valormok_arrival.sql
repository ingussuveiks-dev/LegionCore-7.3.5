-- Chawg and Andorel offer these quests after the Airborne Again hand-in.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
     `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,14462,0,0,8,0,24497,0,0,0,0,'','Where''s My Head? - Airborne Again rewarded'),
    (19,0,24433,0,0,8,0,24497,0,0,0,0,'','Let Them Feast on Fear - Airborne Again rewarded'),
    (19,0,24434,0,0,8,0,24497,0,0,0,0,'','Commando Drop - Airborne Again rewarded')
ON DUPLICATE KEY UPDATE `Comment` = VALUES(`Comment`);
