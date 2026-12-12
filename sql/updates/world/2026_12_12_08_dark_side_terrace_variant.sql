-- The 35093 variant uses the existing Yrel terrace encounter and Arkeddon objectives of 34054.
-- Keep the original conditions as ElseGroup 0 and admit the alternate quest separately.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=76290 AND `SourceId`=0 AND `ElseGroup`=1 AND `ConditionTarget`=0 AND ((`ConditionTypeOrReference`=9 AND `ConditionValue1`=35093) OR (`ConditionTypeOrReference`=14 AND `ConditionValue1`=34054));
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=23 AND `SourceGroup`=6719 AND `SourceEntry` IN (35,36) AND `SourceId`=0 AND `ElseGroup`=1 AND `ConditionTarget`=0 AND ((`ConditionTypeOrReference` IN (8,14,28) AND `ConditionValue1`=35093) OR (`ConditionTypeOrReference`=14 AND `ConditionValue1`=34054));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,76290,0,1,9,0,35093,0,0,0,0,'','Yrel starts the terrace encounter for active quest 35093'),
(22,1,76290,0,1,14,0,34054,0,0,0,0,'','Use the alternate quest branch when 34054 is absent'),
(23,6719,35,0,1,8,0,35093,0,0,1,0,'','35093 terrace encounter phase before reward'),
(23,6719,35,0,1,14,0,35093,0,0,1,0,'','35093 terrace encounter phase requires the quest'),
(23,6719,35,0,1,14,0,34054,0,0,0,0,'','Use the alternate quest branch when 34054 is absent'),
(23,6719,36,0,1,28,0,35093,0,0,0,0,'','Show terrace Yrel for completed 35093 turn-in'),
(23,6719,36,0,1,14,0,34054,0,0,0,0,'','Use the alternate quest branch when 34054 is absent');
