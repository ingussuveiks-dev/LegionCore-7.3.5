-- Restore Griftah's introductory quests and native lamp purchases.
START TRANSACTION;

INSERT IGNORE INTO `quest_template_addon` (`ID`,`AllowableClasses`,`PrevQuestID`)
VALUES (47591,8,0),(47592,8,47591);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`)
VALUES (103792,47591),(103792,47592);

INSERT IGNORE INTO `npc_vendor` (`entry`,`slot`,`item`,`type`)
VALUES (103792,11,151749,1),(103792,12,151181,1),(103792,13,151180,1);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,47591,0,0,22,0,1220,0,0,0,0,'','Griftah lamp offer - Broken Isles Dalaran'),
    (19,0,47591,0,0,23,0,8011,0,0,0,0,'','Griftah lamp offer - Hall of Shadows'),
    (19,0,47592,0,0,22,0,1220,0,0,0,0,'','Griftah polishing offer - Broken Isles Dalaran'),
    (19,0,47592,0,0,23,0,8011,0,0,0,0,'','Griftah polishing offer - Hall of Shadows'),
    (25,103792,151749,0,0,15,0,8,0,0,0,0,'','Griftah Dubious Lamp - Rogue'),
    (25,103792,151749,0,0,9,0,47591,0,0,0,0,'','Griftah Dubious Lamp - active purchase quest'),
    (25,103792,151181,0,0,15,0,8,0,0,0,0,'','Griftah shining kit - Rogue'),
    (25,103792,151181,0,0,9,0,47592,0,0,0,0,'','Griftah shining kit - active polishing quest'),
    (25,103792,151180,0,0,15,0,8,0,0,0,0,'','Griftah replacement Grimy Lamp - Rogue'),
    (25,103792,151180,0,0,8,0,47591,0,0,0,0,'','Griftah replacement Grimy Lamp - original purchase rewarded'),
    (25,103792,151180,0,0,8,0,47592,0,0,1,0,'','Griftah replacement Grimy Lamp - polishing reward pending'),
    (25,103792,151180,0,0,2,0,151180,1,1,1,0,'','Griftah replacement Grimy Lamp - no existing lamp'),
    (25,103792,151180,0,0,2,0,151197,1,1,1,0,'','Griftah replacement Grimy Lamp - no existing polished lamp');

COMMIT;
