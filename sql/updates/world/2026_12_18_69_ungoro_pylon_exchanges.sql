-- The six repeatable crystal exchanges are unlocked by Nablya's observation quest reward.
UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` | 1 WHERE `ID` BETWEEN 24724 AND 24729;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,24724,0,0,8,0,24695,0,0,0,0,'','Crystal Restore requires Ever Watching From Above rewarded'),
(19,0,24725,0,0,8,0,24695,0,0,0,0,'','Crystal Charge requires Ever Watching From Above rewarded'),
(19,0,24726,0,0,8,0,24695,0,0,0,0,'','Crystal Force requires Ever Watching From Above rewarded'),
(19,0,24727,0,0,8,0,24695,0,0,0,0,'','Crystal Spire requires Ever Watching From Above rewarded'),
(19,0,24728,0,0,8,0,24695,0,0,0,0,'','Crystal Ward requires Ever Watching From Above rewarded'),
(19,0,24729,0,0,8,0,24695,0,0,0,0,'','Crystal Yield requires Ever Watching From Above rewarded');
