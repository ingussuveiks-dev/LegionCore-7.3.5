-- Emry offers both assignments after Our Boys on the Shore has been turned in.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,27341,0,0,8,0,27338,0,0,0,0,'','Scouting the Shore requires Our Boys on the Shore rewarded'),
    (19,0,27366,0,0,8,0,27338,0,0,0,0,'','Landgrab requires Our Boys on the Shore rewarded');

-- Keep the native exploration objective and the two existing alternatives into Bird Down.
INSERT IGNORE INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (6245,'at_quest_arrival');

UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` | 2 WHERE `ID`=27341;
