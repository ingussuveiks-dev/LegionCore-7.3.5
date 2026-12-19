-- L'ghorek offers both preparations after the actual Communing delivery.
UPDATE `quest_template_addon` SET `PrevQuestID`=26140
WHERE `ID` IN (26141,26142) AND `PrevQuestID`=0;

-- Either preparation may be turned in first. Both rewards precede possession of a Bound Torrent.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,26154,0,0,8,0,26141,0,0,0,0,'','Twilight Extermination requires the rewarded Runestones of Binding'),
(19,0,26154,0,0,8,0,26142,0,0,0,0,'','Twilight Extermination requires the rewarded Ascend No More');
