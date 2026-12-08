-- Restore Griftah's weekly exchange and its smaller repeatable follow-up.
START TRANSACTION;

INSERT INTO `quest_template_addon` (`ID`,`AllowableClasses`,`PrevQuestID`,`SpecialFlags`)
VALUES (47594,8,47605,1),(47595,8,47605,1)
ON DUPLICATE KEY UPDATE `AllowableClasses`=8,`PrevQuestID`=47605,`SpecialFlags`=`SpecialFlags` | 1;

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`)
VALUES (103792,47594),(103792,47595);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,47594,0,0,22,0,1220,0,0,0,0,'','Griftah weekly exchange - Broken Isles Dalaran'),
    (19,0,47594,0,0,23,0,8011,0,0,0,0,'','Griftah weekly exchange - Hall of Shadows'),
    (19,0,47595,0,0,22,0,1220,0,0,0,0,'','Griftah additional exchange - Broken Isles Dalaran'),
    (19,0,47595,0,0,23,0,8011,0,0,0,0,'','Griftah additional exchange - Hall of Shadows'),
    (19,0,47595,0,0,8,0,47594,0,0,0,0,'','Griftah additional exchange - weekly exchange rewarded');

COMMIT;
