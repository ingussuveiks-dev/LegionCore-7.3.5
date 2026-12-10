START TRANSACTION;
UPDATE `smart_scripts` SET `link`=1, `event_flags`=`event_flags`|1,
    `comment`='Spore-be-Gone Turret - Credit the activation once'
    WHERE `entryorguid`=81135 AND `source_type`=0 AND `id`=0 AND `event_type`=8 AND `event_param1`=165401 AND `action_type`=33;
UPDATE `smart_scripts` SET `link`=2, `event_type`=61, `event_param1`=0,
    `comment`='Spore-be-Gone Turret - Despawn after activation'
    WHERE `entryorguid`=81135 AND `source_type`=0 AND `id`=1 AND `event_type`=8 AND `event_param1`=165401 AND `action_type`=41;
UPDATE `smart_scripts` SET `event_type`=61, `event_param1`=0,
    `comment`='Spore-be-Gone Turret - Mark the activated turret as not selectable'
    WHERE `entryorguid`=81135 AND `source_type`=0 AND `id`=2 AND `event_type`=8 AND `event_param1`=165401 AND `action_type`=18;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=81135
    AND `SourceEntry`=165401 AND `SourceId`=0 AND `ElseGroup`=0
    AND `ConditionTarget`=0 AND `ConditionTypeOrReference` IN (9,32,35,36);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
    `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (18,81135,165401,0,0,9,0,35079,0,0,0,0,'','Spore-be-Gone Turret - active Spore-be-Gone'),
    (18,81135,165401,0,0,32,0,16,0,0,0,0,'','Spore-be-Gone Turret - player interaction'),
    (18,81135,165401,0,0,36,0,0,0,0,0,0,'','Spore-be-Gone Turret - living player'),
    (18,81135,165401,0,0,35,0,1,5,4,0,0,'','Spore-be-Gone Turret - interaction within five yards');
COMMIT;
