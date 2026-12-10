START TRANSACTION;
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=35022 AND `PrevQuestID`=35231;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=35022 AND `SourceId`=0 AND `ConditionTarget`=0
    AND ((`ElseGroup`=0 AND ((`ConditionTypeOrReference`=6 AND `ConditionValue1`=469) OR (`ConditionTypeOrReference`=8 AND `ConditionValue1`=35393)))
      OR (`ElseGroup`=1 AND ((`ConditionTypeOrReference`=6 AND `ConditionValue1`=67) OR (`ConditionTypeOrReference`=8 AND `ConditionValue1`=35231))));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
    `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (19,0,35022,0,0,6,0,469,0,0,0,0,'','Lighting The Darkness - Alliance'),
    (19,0,35022,0,0,8,0,35393,0,0,0,0,'','Lighting The Darkness - Alliance Spiritual Matters rewarded'),
    (19,0,35022,0,1,6,0,67,0,0,0,0,'','Lighting The Darkness - Horde'),
    (19,0,35022,0,1,8,0,35231,0,0,0,0,'','Lighting The Darkness - Horde Spiritual Matters rewarded');
COMMIT;
