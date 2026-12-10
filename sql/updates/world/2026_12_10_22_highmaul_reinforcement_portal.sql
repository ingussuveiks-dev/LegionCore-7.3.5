START TRANSACTION;
UPDATE `smart_scripts` SET `link`=2 WHERE `entryorguid`=81374 AND `source_type`=0 AND `event_type`=73 AND `action_type`=85 AND `id` IN (0,1);
UPDATE `smart_scripts` SET `event_type`=61 WHERE `entryorguid`=81374 AND `source_type`=0 AND `id`=2 AND `event_type`=73 AND `action_type`=41;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=81374 AND `SourceId`=0 AND `SourceGroup` IN (1,2)
    AND ((`SourceGroup`=1 AND `ElseGroup`=0) OR (`SourceGroup`=2 AND `ElseGroup`=1)) AND `ConditionTarget`=0 AND `ConditionTypeOrReference` IN (9,32,35,36);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
    `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (22,1,81374,0,0,9,0,35159,0,0,0,0,'','Highmaul portal - active Horde quest'),
    (22,2,81374,0,1,9,0,34877,0,0,0,0,'','Highmaul portal - active Alliance quest'),
    (22,1,81374,0,0,32,0,16,0,0,0,0,'','Highmaul portal - player clicks Horde route'),
    (22,2,81374,0,1,32,0,16,0,0,0,0,'','Highmaul portal - player clicks Alliance route'),
    (22,1,81374,0,0,36,0,0,0,0,0,0,'','Highmaul portal - alive Horde participant'),
    (22,2,81374,0,1,36,0,0,0,0,0,0,'','Highmaul portal - alive Alliance participant'),
    (22,1,81374,0,0,35,0,1,5,4,0,0,'','Highmaul portal - Horde interaction distance'),
    (22,2,81374,0,1,35,0,1,5,4,0,0,'','Highmaul portal - Alliance interaction distance');
COMMIT;
