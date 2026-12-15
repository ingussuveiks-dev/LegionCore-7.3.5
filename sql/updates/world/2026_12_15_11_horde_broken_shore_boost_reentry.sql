-- The boost ship starts 40518 without rewarding the normal preparation.
-- Reuse the embarkation phase while the Horde player is at Captain Russo's port.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,
 `ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(23,14,2,0,2,6,0,67,0,0,0,0,'','Broken Shore boost embarkation - Horde'),
(23,14,2,0,2,9,0,40518,0,0,0,0,'','Broken Shore boost embarkation - assault quest incomplete'),
(23,14,2,0,2,23,0,374,0,0,0,0,'','Broken Shore boost embarkation - Captain Russo port');
