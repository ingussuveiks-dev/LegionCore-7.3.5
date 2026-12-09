-- Olin's captive phase belongs to players who still need the rescue.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=6720 AND `SourceEntry`=14
  AND `SourceId`=0 AND `ConditionTarget`=0 AND `ConditionValue1`=34462
  AND `NegativeCondition`=1
  AND ((`ElseGroup`=0 AND `ConditionTypeOrReference`=14) OR (`ElseGroup`=1 AND `ConditionTypeOrReference`=8));

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,6720,14,0,0,9,0,34462,0,0,0,0,'','Show Olin while Winds of Change is incomplete'),
    (18,80577,162720,0,0,9,0,34462,0,0,0,0,'','The prisoner can be released during Winds of Change'),
    (18,80577,162720,0,0,36,0,0,0,0,0,0,'','The rescuer is alive'),
    (18,80577,162720,0,0,35,0,1,5,4,0,0,'','The rescuer is within reach of the prisoner'),
    (18,80578,46598,0,0,32,0,16,0,0,1,0,'','The cage seat is reserved for its NPC accessory');
