START TRANSACTION;
UPDATE `smart_scripts` SET `link`=1, `event_flags`=`event_flags`|1,
    `comment`='Thorny Leafling - Credit the punt once'
    WHERE `entryorguid`=85809 AND `source_type`=0 AND `id`=0 AND `event_type`=8 AND `event_param1`=171389 AND `action_type`=33;
UPDATE `smart_scripts` SET `link`=2, `event_type`=61, `event_param1`=0,
    `comment`='Thorny Leafling - Set dynamic flags after the credited punt'
    WHERE `entryorguid`=85809 AND `source_type`=0 AND `id`=1 AND `event_type`=8 AND `event_param1`=171389 AND `action_type`=94;
UPDATE `smart_scripts` SET `event_type`=61, `event_param1`=0,
    `comment`='Thorny Leafling - Despawn after the credited punt'
    WHERE `entryorguid`=85809 AND `source_type`=0 AND `id`=2 AND `event_type`=8 AND `event_param1`=171389 AND `action_type`=41;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=85809
    AND `SourceEntry`=171389 AND `SourceId`=0 AND `ElseGroup`=0
    AND `ConditionTarget`=0 AND `ConditionTypeOrReference` IN (9,32,35,36);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
    `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (18,85809,171389,0,0,9,0,36571,0,0,0,0,'','Thorny Leafling - active Iyun Weald objective'),
    (18,85809,171389,0,0,32,0,16,0,0,0,0,'','Thorny Leafling - player interaction'),
    (18,85809,171389,0,0,36,0,0,0,0,0,0,'','Thorny Leafling - living player'),
    (18,85809,171389,0,0,35,0,1,5,4,0,0,'','Thorny Leafling - interaction within five yards');
COMMIT;
