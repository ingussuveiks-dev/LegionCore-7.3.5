-- Commit each arrival in its own LOS event before starting the shared dialogue timer.
UPDATE `smart_scripts`
SET `link`=1, `action_type`=33, `action_param1`=80834, `target_type`=7,
    `comment`='Memory of Lithic - Friendly LOS - Credit the arriving player'
WHERE `entryorguid`=80834 AND `source_type`=0 AND `id`=0 AND `event_type`=10;

DELETE FROM `smart_scripts` WHERE `entryorguid`=80834 AND `source_type`=0 AND `id`=1;
INSERT INTO `smart_scripts`
    (`entryorguid`, `source_type`, `id`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`)
VALUES
    (80834, 0, 1, 61, 80, 8083400, 1, 'Memory of Lithic - Link - Start the original dialogue');

DELETE FROM `smart_scripts`
WHERE `entryorguid`=8083400 AND `source_type`=9 AND `id`=0 AND `action_type`=33 AND `action_param1`=80834;

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=80834 AND `SourceId`=0
    AND `ElseGroup`=0 AND `ConditionTypeOrReference`=41 AND `ConditionTarget`=0
    AND `ConditionValue1`=35013 AND `ConditionValue2`=80834 AND `ConditionValue3`=1 AND `NegativeCondition`=1;
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`)
VALUES
    (22, 1, 80834, 0, 0, 41, 0, 35013, 80834, 1, 1, 'Memory of Lithic requires an unfinished arrival objective');
