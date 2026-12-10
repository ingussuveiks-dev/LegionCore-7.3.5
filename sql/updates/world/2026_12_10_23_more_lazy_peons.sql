START TRANSACTION;
UPDATE `smart_scripts` SET `id`=2, `event_type`=61, `comment`='Lazy Peon - Despawn after eligible quest interaction'
    WHERE `entryorguid`=79906 AND `source_type`=0 AND `id`=0 AND `event_type`=73 AND `action_type`=41;
UPDATE `smart_scripts` SET `link`=2, `event_flags`=`event_flags`|1, `target_type`=7, `target_param1`=0,
    `comment`='Lazy Peon - Credit the player who interacted'
    WHERE `entryorguid`=79906 AND `source_type`=0 AND `id`=1 AND `event_type`=73 AND `action_type`=33;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=79906 AND `SourceId`=0
    AND `SourceGroup`=2 AND `ElseGroup`=0 AND `ConditionTarget`=0 AND `ConditionTypeOrReference` IN (9,32,35,36);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
    `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (22,2,79906,0,0,9,0,34808,0,0,0,0,'','Lazy Peon - active More Lazy Peons'),
    (22,2,79906,0,0,32,0,16,0,0,0,0,'','Lazy Peon - player interaction'),
    (22,2,79906,0,0,36,0,0,0,0,0,0,'','Lazy Peon - living player'),
    (22,2,79906,0,0,35,0,1,5,4,0,0,'','Lazy Peon - interaction within five yards');
COMMIT;
