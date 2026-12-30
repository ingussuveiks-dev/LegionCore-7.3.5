-- Rok'tar offers both shore assignments after The Southern Flank is turned in.
-- Juice requires both rewards. These quest-accept conditions leave existing logs and turn-ins intact.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,27610,0,0,8,0,27607,0,0,0,0,'','Scouting the Shore requires The Southern Flank rewarded'),
    (19,0,27611,0,0,8,0,27607,0,0,0,0,'','Blood on the Sand requires The Southern Flank rewarded'),
    (19,0,27622,0,0,8,0,27610,0,0,0,0,'','Mo Better Shredder requires Scouting the Shore rewarded'),
    (19,0,27622,0,0,8,0,27611,0,0,0,0,'','Mo Better Shredder requires Blood on the Sand rewarded');

-- Preserve the Legion objective slot and use the native trigger centered on the scouting POI.
INSERT IGNORE INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (6304,'at_quest_arrival');

UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` | 2 WHERE `ID`=27610;
