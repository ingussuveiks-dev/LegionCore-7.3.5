-- The grave uses the EventObject SmartScript (13), not the scene script type (10).
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (22,1,186,13,0,9,0,42484,0,0,0,0,'','Nazgrim grave - The Firstborn Rises is in progress'),
    (22,1,186,13,0,15,0,32,0,0,0,0,'','Nazgrim grave - Death Knight');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=186
    AND `SourceId`=10 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=9 AND `ConditionTarget`=0
    AND `ConditionValue1`=42484 AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=0;

-- Cast the original button on the entering invoker in the current update, while the grave can check its receipt.
UPDATE `smart_scripts` SET `action_type`=86,`action_param2`=2,`action_param3`=7,
    `comment`='Nazgrim grave - Invoker casts the Raise Nazgrim action on self'
WHERE `entryorguid`=186 AND `source_type`=13 AND `id`=0 AND `link`=0 AND `event_type`=89
  AND `action_type`=85 AND `action_param1`=213932 AND `action_param2`=0 AND `action_param3`=1 AND `target_type`=7;
